package org.openadsb.feeder

import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.Service
import android.content.Intent
import android.content.pm.ServiceInfo
import android.os.Binder
import android.os.Build
import android.os.IBinder
import android.os.SystemClock
import kotlinx.coroutines.CancellationException
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.NonCancellable
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.cancelAndJoin
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.launch
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import kotlinx.coroutines.withContext

/** Owns exactly one native rtl_tcp session and publishes bounded status snapshots to the UI. */
class ReceiverService : Service() {
    inner class LocalBinder : Binder() {
        val receiverState: StateFlow<ReceiverUiState> = mutableState.asStateFlow()
    }

    private val mutableState = MutableStateFlow(ReceiverUiState())
    private val binder = LocalBinder()
    private val serviceScope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)
    private val lifecycleMutex = Mutex()
    private val nativeMutex = Mutex()
    private var nativeHandle = 0L
    private var nativeConfig: ReceiverConfig? = null
    private var monitorJob: Job? = null
    private var stopJob: Job? = null

    override fun onBind(intent: Intent?): IBinder = binder

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        when (intent?.action) {
            ACTION_STOP -> {
                stopJob?.cancel()
                stopJob = serviceScope.launch {
                    stopSession()
                    stopForeground(STOP_FOREGROUND_REMOVE)
                    stopSelf(startId)
                }
            }
            ACTION_START -> {
                startAsForeground()
                val config = ReceiverConfig(
                    host = intent.getStringExtra(EXTRA_HOST) ?: ReceiverConfig().host,
                    port = intent.getIntExtra(EXTRA_PORT, ReceiverConfig().port),
                )
                serviceScope.launch { startSession(config, startId) }
            }
            else -> {
                // A sticky restart must not silently reconnect using stale or implicit settings.
                stopSelf(startId)
                return START_NOT_STICKY
            }
        }
        return START_NOT_STICKY
    }

    private fun startAsForeground() {
        ensureNotificationChannel()
        val notification = buildNotification("RTL-TCP receiver is starting")
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
            startForeground(
                NOTIFICATION_ID,
                notification,
                ServiceInfo.FOREGROUND_SERVICE_TYPE_CONNECTED_DEVICE,
            )
        } else {
            startForeground(NOTIFICATION_ID, notification)
        }
    }

    private fun ensureNotificationChannel() {
        val manager = getSystemService(NotificationManager::class.java)
        manager.createNotificationChannel(
            NotificationChannel(CHANNEL_ID, "Receiver status", NotificationManager.IMPORTANCE_LOW)
                .apply { description = "Shows the state of the external RTL-TCP receiver connection." },
        )
    }

    private fun buildNotification(status: String): Notification =
        Notification.Builder(this, CHANNEL_ID)
            .setSmallIcon(android.R.drawable.stat_sys_upload)
            .setContentTitle("OpenADSB Feeder")
            .setContentText(status)
            .setCategory(Notification.CATEGORY_SERVICE)
            .setOngoing(true)
            .build()

    private fun updateNotification(state: ReceiverUiState) {
        val status = when {
            state.hasFreshIq -> "Receiving live IQ data · ${state.processedIqSamples} samples"
            state.phase == ReceiverPhase.CONNECTING -> "Connecting to RTL-TCP receiver"
            state.phase == ReceiverPhase.RECONNECTING -> "RTL-TCP disconnected · reconnecting"
            state.phase == ReceiverPhase.ERROR -> "Receiver error · open app for details"
            state.phase == ReceiverPhase.STOPPING -> "Stopping receiver"
            else -> "Connected · waiting for IQ data"
        }
        try {
            getSystemService(NotificationManager::class.java).notify(NOTIFICATION_ID, buildNotification(status))
        } catch (_: SecurityException) {
            // Notification permission can be revoked while the already-running service remains active.
        }
    }

    private suspend fun startSession(config: ReceiverConfig, startId: Int) {
        lifecycleMutex.withLock { startSessionLocked(config, startId) }
    }

    private suspend fun startSessionLocked(config: ReceiverConfig, startId: Int) {
        if (!NativeBridge.isAvailable) {
            mutableState.value = ReceiverUiState(phase = ReceiverPhase.ERROR, lastError = NativeBridge.unavailableMessage)
            stopForeground(STOP_FOREGROUND_REMOVE)
            stopSelf(startId)
            return
        }
        if (config.host.isBlank() || config.host.length > 253 || config.port !in 1..65535) {
            mutableState.value = ReceiverUiState(phase = ReceiverPhase.ERROR, lastError = "Enter a valid RTL-TCP host and port.")
            stopForeground(STOP_FOREGROUND_REMOVE)
            stopSelf(startId)
            return
        }

        val handle = withContext(Dispatchers.IO) {
            nativeMutex.withLock {
                if (nativeHandle != 0L && nativeConfig == config) return@withLock nativeHandle
                if (nativeHandle != 0L) {
                    NativeBridge.nativeStopSession(nativeHandle)
                    NativeBridge.nativeDestroySession(nativeHandle)
                    nativeHandle = 0L
                    nativeConfig = null
                }
                val created = NativeBridge.nativeCreateSession(config.host, config.port)
                if (created == 0L) return@withLock 0L
                val configured = NativeBridge.nativeConfigureSession(
                    created,
                    config.centerFrequencyHz,
                    config.sampleRateHz,
                    config.agcEnabled,
                    config.gainDb != null,
                    config.gainDb ?: 0.0,
                )
                if (!configured) {
                    val error = NativeBridge.nativeGetLastError(created)
                    NativeBridge.nativeDestroySession(created)
                    mutableState.value = ReceiverUiState(phase = ReceiverPhase.ERROR, lastError = error.ifBlank { "Receiver configuration was rejected." })
                    return@withLock 0L
                }
                nativeHandle = created
                nativeConfig = config
                created
            }
        }
        if (handle == 0L) {
            if (mutableState.value.phase != ReceiverPhase.ERROR) {
                mutableState.value = ReceiverUiState(phase = ReceiverPhase.ERROR, lastError = "Could not create the native receiver session.")
            }
            stopForeground(STOP_FOREGROUND_REMOVE)
            stopSelf(startId)
            return
        }

        val started = withContext(Dispatchers.IO) {
            nativeMutex.withLock { NativeBridge.nativeStartSession(handle) }
        }
        if (!started) {
            val error = withContext(Dispatchers.IO) {
                nativeMutex.withLock { NativeBridge.nativeGetLastError(handle) }
            }
            mutableState.value = ReceiverUiState(phase = ReceiverPhase.ERROR, lastError = error.ifBlank { "Native receiver could not start." })
            releaseNativeSession()
            stopForeground(STOP_FOREGROUND_REMOVE)
            stopSelf(startId)
            return
        }

        monitorJob?.cancelAndJoin()
        monitorJob = serviceScope.launch(Dispatchers.IO) { monitorSession(handle) }
    }

    private suspend fun monitorSession(handle: Long) {
        var lastAircraftQueryElapsedMs = 0L
        try {
            while (true) {
                val packet = nativeMutex.withLock {
                    if (nativeHandle != handle) {
                        null
                    } else {
                        val fields = NativeBridge.nativeGetSnapshot(handle)
                        if (fields == null) {
                            Triple(null, "Native receiver session is no longer available.", null)
                        } else {
                            val now = SystemClock.elapsedRealtime()
                            val aircraftRows = if (lastAircraftQueryElapsedMs == 0L ||
                                now - lastAircraftQueryElapsedMs >= AIRCRAFT_POLL_INTERVAL_MS
                            ) {
                                lastAircraftQueryElapsedMs = now
                                NativeBridge.nativeGetAircraftRows(handle)
                            } else {
                                null
                            }
                            Triple(fields, NativeBridge.nativeGetLastError(handle), aircraftRows)
                        }
                    }
                } ?: return
                val current = packet.first?.let {
                    ReceiverUiState.fromNative(it, packet.second, packet.third, mutableState.value.aircraft)
                } ?: ReceiverUiState(phase = ReceiverPhase.ERROR, lastError = packet.second)
                mutableState.value = current
                updateNotification(current)
                if (current.phase == ReceiverPhase.ERROR) return
                delay(POLL_INTERVAL_MS)
            }
        } catch (_: CancellationException) {
            // Stop is serialized with native calls by nativeMutex below.
        } catch (_: Throwable) {
            mutableState.value = ReceiverUiState(phase = ReceiverPhase.ERROR, lastError = "Receiver status polling failed.")
        }
    }

    private suspend fun stopSession() {
        lifecycleMutex.withLock {
            mutableState.value = mutableState.value.copy(
                phase = ReceiverPhase.STOPPING,
                connected = false,
                lastError = null,
            )
            monitorJob?.cancelAndJoin()
            releaseNativeSession()
            mutableState.value = ReceiverUiState()
        }
    }

    private suspend fun releaseNativeSession() {
        withContext(Dispatchers.IO + NonCancellable) {
            nativeMutex.withLock {
                val handle = nativeHandle
                nativeHandle = 0L
                nativeConfig = null
                if (handle != 0L) {
                    NativeBridge.nativeStopSession(handle)
                    NativeBridge.nativeDestroySession(handle)
                }
            }
        }
    }

    override fun onDestroy() {
        // Normal UI stop awaits native cancellation. This fallback covers service teardown.
        serviceScope.cancel()
        if (NativeBridge.isAvailable) {
            CoroutineScope(SupervisorJob() + Dispatchers.IO).launch {
                nativeMutex.withLock {
                    val handle = nativeHandle
                    nativeHandle = 0L
                    nativeConfig = null
                    if (handle != 0L) {
                        NativeBridge.nativeStopSession(handle)
                        NativeBridge.nativeDestroySession(handle)
                    }
                }
            }
        }
        super.onDestroy()
    }

    companion object {
        const val ACTION_START = "org.openadsb.feeder.action.START_RECEIVER"
        const val ACTION_STOP = "org.openadsb.feeder.action.STOP_RECEIVER"
        const val EXTRA_HOST = "org.openadsb.feeder.extra.HOST"
        const val EXTRA_PORT = "org.openadsb.feeder.extra.PORT"
        private const val CHANNEL_ID = "openadsb_receiver"
        private const val NOTIFICATION_ID = 4109
        private const val POLL_INTERVAL_MS = 500L
        private const val AIRCRAFT_POLL_INTERVAL_MS = 2_000L
    }
}
