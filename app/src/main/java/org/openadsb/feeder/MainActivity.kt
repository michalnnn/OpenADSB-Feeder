package org.openadsb.feeder

import android.Manifest
import android.content.ComponentName
import android.content.Intent
import android.content.ServiceConnection
import android.content.pm.PackageManager
import android.os.Build
import android.os.Bundle
import android.os.IBinder
import androidx.activity.ComponentActivity
import androidx.activity.result.contract.ActivityResultContracts
import androidx.activity.compose.setContent
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.clickable
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.lifecycle.lifecycleScope
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.ui.unit.dp
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import kotlinx.coroutines.Job
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.collect

class MainActivity : ComponentActivity() {
    private val stationRepository by lazy { StationLocationRepository(applicationContext) }
    private val receiverStateMutable = MutableStateFlow(ReceiverUiState())
    private val receiverPermissionMessageMutable = MutableStateFlow<String?>(null)
    private var pendingReceiverConfig: ReceiverConfig? = null
    private var receiverStateJob: Job? = null
    private var isReceiverBound = false

    private val notificationPermission = registerForActivityResult(ActivityResultContracts.RequestPermission()) { granted ->
        val pending = pendingReceiverConfig
        pendingReceiverConfig = null
        if (granted && pending != null) {
            startReceiverService(pending)
        } else if (pending != null) {
            receiverPermissionMessageMutable.value =
                "Notification permission was denied. The app did not start its foreground receiver service."
        }
    }

    private val receiverConnection = object : ServiceConnection {
        override fun onServiceConnected(name: ComponentName?, binder: IBinder?) {
            val localBinder = binder as? ReceiverService.LocalBinder ?: return
            receiverStateJob?.cancel()
            receiverStateJob = lifecycleScope.launch {
                localBinder.receiverState.collect { receiverStateMutable.value = it }
            }
        }

        override fun onServiceDisconnected(name: ComponentName?) {
            receiverStateJob?.cancel()
            receiverStateMutable.value = ReceiverUiState(
                phase = ReceiverPhase.ERROR,
                lastError = "Android disconnected from the receiver service.",
            )
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent {
            FeederApp(
                stationRepository = stationRepository,
                receiverState = receiverStateMutable.asStateFlow(),
                receiverPermissionMessage = receiverPermissionMessageMutable.asStateFlow(),
                onStartReceiver = ::requestReceiverStart,
                onStopReceiver = ::stopReceiverService,
            )
        }
    }

    override fun onStart() {
        super.onStart()
        if (!isReceiverBound) {
            isReceiverBound = bindService(Intent(this, ReceiverService::class.java), receiverConnection, BIND_AUTO_CREATE)
        }
    }

    override fun onStop() {
        receiverStateJob?.cancel()
        receiverStateJob = null
        if (isReceiverBound) {
            unbindService(receiverConnection)
            isReceiverBound = false
        }
        super.onStop()
    }

    private fun requestReceiverStart(config: ReceiverConfig) {
        receiverPermissionMessageMutable.value = null
        if (Build.VERSION.SDK_INT >= 33 &&
            checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED
        ) {
            pendingReceiverConfig = config
            notificationPermission.launch(Manifest.permission.POST_NOTIFICATIONS)
            return
        }
        startReceiverService(config)
    }

    private fun startReceiverService(config: ReceiverConfig) {
        val intent = Intent(this, ReceiverService::class.java)
            .setAction(ReceiverService.ACTION_START)
            .putExtra(ReceiverService.EXTRA_HOST, config.host)
            .putExtra(ReceiverService.EXTRA_PORT, config.port)
        startForegroundService(intent)
    }

    private fun stopReceiverService() {
        startService(Intent(this, ReceiverService::class.java).setAction(ReceiverService.ACTION_STOP))
    }

    override fun onDestroy() {
        stationRepository.close()
        super.onDestroy()
    }
}

private val feederPages = listOf("Dashboard", "Live map", "Aircraft", "Setup")

@Composable
private fun FeederApp(
    stationRepository: StationLocationRepository,
    receiverState: StateFlow<ReceiverUiState>,
    receiverPermissionMessage: StateFlow<String?>,
    onStartReceiver: (ReceiverConfig) -> Unit,
    onStopReceiver: () -> Unit,
) {
    var selectedPage by rememberSaveable { mutableIntStateOf(0) }
    var selectedAircraftIcao by rememberSaveable { mutableStateOf<String?>(null) }
    var demoRunning by rememberSaveable { mutableStateOf(false) }
    val actualReceiverState by receiverState.collectAsState()
    val permissionMessage by receiverPermissionMessage.collectAsState()

    MaterialTheme(
        colorScheme = darkColorScheme(
            primary = Color(0xFF40D9B3),
            secondary = Color(0xFF78B7FF),
            background = Color(0xFF07111B),
            surface = Color(0xFF101D28),
        ),
    ) {
        Scaffold(
            containerColor = MaterialTheme.colorScheme.background,
            bottomBar = {
                NavigationBar(containerColor = MaterialTheme.colorScheme.surface) {
                    feederPages.forEachIndexed { index, label ->
                        NavigationBarItem(
                            selected = selectedPage == index,
                            onClick = { selectedPage = index },
                            icon = { Text(listOf("⌂", "◎", "✈", "⚙")[index]) },
                            label = { Text(label) },
                        )
                    }
                }
            },
        ) { contentPadding ->
            when (selectedPage) {
                0 -> DashboardScreen(
                    demoRunning = demoRunning,
                    onDemoRunningChange = { demoRunning = it },
                    receiverState = actualReceiverState,
                    receiverPermissionMessage = permissionMessage,
                    onStartReceiver = onStartReceiver,
                    onStopReceiver = onStopReceiver,
                    modifier = Modifier.padding(contentPadding),
                )
                1 -> LiveMapScreen(
                    state = actualReceiverState,
                    modifier = Modifier.padding(contentPadding),
                )
                2 -> {
                    val selectedAircraft = actualReceiverState.aircraft.firstOrNull { it.icaoHex == selectedAircraftIcao }
                    if (selectedAircraftIcao == null) {
                        AircraftListScreen(
                            aircraft = actualReceiverState.aircraft,
                            receiverHasFreshIq = actualReceiverState.hasFreshIq,
                            onSelectAircraft = { selectedAircraftIcao = it.icaoHex },
                            modifier = Modifier.padding(contentPadding),
                        )
                    } else {
                        AircraftDetailScreen(
                            aircraft = selectedAircraft,
                            onBack = { selectedAircraftIcao = null },
                            modifier = Modifier.padding(contentPadding),
                        )
                    }
                }
                else -> StationSetupScreen(
                    repository = stationRepository,
                    modifier = Modifier.padding(contentPadding),
                )
            }
        }
    }
}

@Composable
private fun StationSetupScreen(repository: StationLocationRepository, modifier: Modifier = Modifier) {
    val scope = rememberCoroutineScope()
    var savedStation by remember { mutableStateOf<StationConfiguration?>(null) }
    var loaded by remember { mutableStateOf(false) }
    var edited by rememberSaveable { mutableStateOf(false) }
    var stationName by rememberSaveable { mutableStateOf("") }
    var latitude by rememberSaveable { mutableStateOf("") }
    var longitude by rememberSaveable { mutableStateOf("") }
    var altitude by rememberSaveable { mutableStateOf("") }
    var userConfirmed by rememberSaveable { mutableStateOf(false) }
    var saving by remember { mutableStateOf(false) }
    var feedback by remember { mutableStateOf<String?>(null) }
    var feedbackIsError by remember { mutableStateOf(false) }

    LaunchedEffect(repository) {
        val stored = withContext(Dispatchers.IO) { repository.load() }
        savedStation = stored
        if (!edited) {
            stationName = stored?.name.orEmpty()
            latitude = stored?.latitudeDegrees?.toString().orEmpty()
            longitude = stored?.longitudeDegrees?.toString().orEmpty()
            altitude = stored?.altitudeMeters?.toString().orEmpty()
        }
        loaded = true
    }

    Column(
        modifier = modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(horizontal = 20.dp, vertical = 24.dp),
        verticalArrangement = Arrangement.spacedBy(14.dp),
    ) {
        Text("STATION", style = MaterialTheme.typography.labelLarge, color = MaterialTheme.colorScheme.primary)
        Text("Antenna location", style = MaterialTheme.typography.headlineMedium, fontWeight = FontWeight.SemiBold)
        Text(
            "Enter the antenna and receiver location. Phone location is not assumed to be the station location.",
            color = MaterialTheme.colorScheme.onSurfaceVariant,
        )

        if (savedStation != null) {
            Card(colors = CardDefaults.cardColors(containerColor = Color(0xFF17313A))) {
                Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
                    Text("SAVED · USER VERIFIED", color = MaterialTheme.colorScheme.primary, fontWeight = FontWeight.Bold)
                    Text(savedStation!!.name, style = MaterialTheme.typography.titleMedium)
                    Text("${savedStation!!.latitudeDegrees}, ${savedStation!!.longitudeDegrees} · ${savedStation!!.source}")
                    savedStation!!.altitudeMeters?.let { Text("Altitude: $it m") }
                }
            }
        } else if (loaded) {
            Text("No station location has been saved.", color = MaterialTheme.colorScheme.onSurfaceVariant)
        }

        OutlinedTextField(
            value = stationName,
            onValueChange = { stationName = it; edited = true; userConfirmed = false },
            label = { Text("Station name") },
            singleLine = true,
            enabled = loaded && !saving,
            modifier = Modifier.fillMaxWidth(),
        )
        OutlinedTextField(
            value = latitude,
            onValueChange = { latitude = it; edited = true; userConfirmed = false },
            label = { Text("Latitude (degrees)") },
            singleLine = true,
            enabled = loaded && !saving,
            keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Decimal),
            modifier = Modifier.fillMaxWidth(),
        )
        OutlinedTextField(
            value = longitude,
            onValueChange = { longitude = it; edited = true; userConfirmed = false },
            label = { Text("Longitude (degrees)") },
            singleLine = true,
            enabled = loaded && !saving,
            keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Decimal),
            modifier = Modifier.fillMaxWidth(),
        )
        OutlinedTextField(
            value = altitude,
            onValueChange = { altitude = it; edited = true; userConfirmed = false },
            label = { Text("Altitude above sea level (metres, optional)") },
            singleLine = true,
            enabled = loaded && !saving,
            keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Decimal),
            modifier = Modifier.fillMaxWidth(),
        )

        Row(verticalAlignment = Alignment.CenterVertically) {
            Checkbox(checked = userConfirmed, onCheckedChange = { userConfirmed = it }, enabled = loaded && !saving)
            Text("I confirmed these coordinates match the antenna location.")
        }
        Button(
            onClick = {
                saving = true
                feedback = null
                scope.launch {
                    val result = withContext(Dispatchers.IO) {
                        repository.saveManual(stationName, latitude, longitude, altitude, userConfirmed)
                    }
                    savedStation = result.station ?: savedStation
                    if (result.station != null) edited = false
                    feedbackIsError = result.errorMessage != null
                    feedback = result.errorMessage ?: "Station location saved on this device."
                    userConfirmed = false
                    saving = false
                }
            },
            enabled = loaded && !saving,
        ) {
            Text(if (saving) "SAVING…" else "SAVE STATION")
        }
        feedback?.let {
            Text(it, color = if (feedbackIsError) MaterialTheme.colorScheme.error else MaterialTheme.colorScheme.primary)
        }
        Text(
            "Source: manual entry. GPS, map selection, cloud sync and terrain-based altitude validation are not available.",
            style = MaterialTheme.typography.bodySmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
        )
    }
}

@Composable
private fun DashboardScreen(
    demoRunning: Boolean,
    onDemoRunningChange: (Boolean) -> Unit,
    receiverState: ReceiverUiState,
    receiverPermissionMessage: String?,
    onStartReceiver: (ReceiverConfig) -> Unit,
    onStopReceiver: () -> Unit,
    modifier: Modifier = Modifier,
) {
    var rtlTcpHost by rememberSaveable { mutableStateOf("127.0.0.1") }
    var rtlTcpPort by rememberSaveable { mutableStateOf("1234") }
    val receiverActive = receiverState.phase in setOf(
        ReceiverPhase.CONNECTING,
        ReceiverPhase.STREAMING,
        ReceiverPhase.RECONNECTING,
        ReceiverPhase.STOPPING,
    )
    val receiverStatus = when {
        receiverState.hasFreshIq -> "LIVE · IQ RECEIVED"
        receiverState.phase == ReceiverPhase.CONNECTING -> "Connecting"
        receiverState.phase == ReceiverPhase.STREAMING -> "Connected · waiting for IQ"
        receiverState.phase == ReceiverPhase.RECONNECTING -> "Reconnecting"
        receiverState.phase == ReceiverPhase.STOPPING -> "Stopping"
        receiverState.phase == ReceiverPhase.ERROR -> "Error"
        else -> "Stopped"
    }
    Column(
        modifier = modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(horizontal = 20.dp, vertical = 24.dp),
        verticalArrangement = Arrangement.spacedBy(16.dp),
    ) {
        Text("OPENADSB FEEDER", style = MaterialTheme.typography.labelLarge, color = MaterialTheme.colorScheme.primary)
        Text("Receiver dashboard", style = MaterialTheme.typography.headlineMedium, fontWeight = FontWeight.SemiBold)
        Text("Local station overview", color = MaterialTheme.colorScheme.onSurfaceVariant)

        Card(colors = CardDefaults.cardColors(containerColor = Color(0xFF17313A))) {
            Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
                Text("DEMO MODE", color = MaterialTheme.colorScheme.primary, fontWeight = FontWeight.Bold)
                Text("Demo controls below are separate from the external RTL-TCP receiver and do not generate aircraft data.")
            }
        }

        Card(colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
            Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
                Text("External RTL-TCP receiver", style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.SemiBold)
                Text(
                    "Connect to a separately running rtl_tcp server. Default endpoint is localhost; Android USB reception is not implemented.",
                    color = MaterialTheme.colorScheme.onSurfaceVariant,
                )
                OutlinedTextField(
                    value = rtlTcpHost,
                    onValueChange = { rtlTcpHost = it },
                    label = { Text("rtl_tcp host") },
                    singleLine = true,
                    enabled = !receiverActive,
                    modifier = Modifier.fillMaxWidth(),
                )
                OutlinedTextField(
                    value = rtlTcpPort,
                    onValueChange = { rtlTcpPort = it.filter { character -> character.isDigit() }.take(5) },
                    label = { Text("Port") },
                    singleLine = true,
                    enabled = !receiverActive,
                    keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Number),
                    modifier = Modifier.fillMaxWidth(),
                )
                Text(receiverStatus, color = if (receiverState.hasFreshIq) MaterialTheme.colorScheme.primary else MaterialTheme.colorScheme.onSurfaceVariant, fontWeight = FontWeight.SemiBold)
                receiverState.lastError?.let { Text(it, color = MaterialTheme.colorScheme.error) }
                receiverPermissionMessage?.let { Text(it, color = MaterialTheme.colorScheme.error) }
                Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
                    Button(
                        onClick = {
                            val port = rtlTcpPort.toIntOrNull() ?: 0
                            onStartReceiver(ReceiverConfig(host = rtlTcpHost.trim(), port = port))
                        },
                        enabled = !receiverActive && rtlTcpHost.isNotBlank() && (rtlTcpPort.toIntOrNull() ?: 0) in 1..65535,
                    ) { Text("START RECEIVER") }
                    OutlinedButton(onClick = onStopReceiver, enabled = receiverActive || receiverState.phase == ReceiverPhase.ERROR) {
                        Text("STOP")
                    }
                }
                ReceiverCounter("IQ blocks", receiverState.acceptedIqBlocks)
                ReceiverCounter("IQ samples", receiverState.processedIqSamples)
                ReceiverCounter("Preamble candidates", receiverState.preambleCandidates)
                ReceiverCounter("Candidate frames", receiverState.candidateFrames)
                ReceiverCounter("CRC-valid DF17", receiverState.crcValidDf17Frames)
                ReceiverCounter("Decoded messages", receiverState.decodedMessages)
                ReceiverCounter("Tracked aircraft", receiverState.trackedAircraft)
            }
        }

        Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
            StatusCard(
                title = "Receiver",
                value = if (demoRunning) "Demo running" else "Stopped",
                detail = "Local UI simulation",
                modifier = Modifier.weight(1f),
            )
            StatusCard(
                title = "USB device",
                value = "Unavailable",
                detail = "USB adapter not implemented",
                modifier = Modifier.weight(1f),
            )
        }

        Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
            StatusCard(title = "Aircraft", value = "0 · DEMO", detail = "No decoded messages", modifier = Modifier.weight(1f))
            StatusCard(title = "Messages", value = "0 · DEMO", detail = "No receiver input", modifier = Modifier.weight(1f))
        }

        Card(colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
            Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
                Text("Demo controls", style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.SemiBold)
                Text("These buttons change only the demo status shown above.", color = MaterialTheme.colorScheme.onSurfaceVariant)
                Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
                    Button(onClick = { onDemoRunningChange(true) }, enabled = !demoRunning) {
                        Text("START DEMO")
                    }
                    OutlinedButton(onClick = { onDemoRunningChange(false) }, enabled = demoRunning) {
                        Text("STOP DEMO")
                    }
                }
            }
        }

        Text(
            "The shared C++ core processes actual IQ delivered by the external rtl_tcp connection. Direct USB reception, receiver-data storage and network outputs are not implemented.",
            style = MaterialTheme.typography.bodySmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
        )
    }
}

@Composable
private fun ReceiverCounter(label: String, value: Long) {
    Row(modifier = Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween) {
        Text(label, color = MaterialTheme.colorScheme.onSurfaceVariant)
        Text(value.toString(), fontWeight = FontWeight.Medium)
    }
}

@Composable
private fun AircraftListScreen(
    aircraft: List<AircraftUiModel>,
    receiverHasFreshIq: Boolean,
    onSelectAircraft: (AircraftUiModel) -> Unit,
    modifier: Modifier = Modifier,
) {
    Column(
        modifier = modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(20.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp),
    ) {
        Text("AIRCRAFT", style = MaterialTheme.typography.labelLarge, color = MaterialTheme.colorScheme.primary)
        Text("Tracked aircraft", style = MaterialTheme.typography.headlineMedium, fontWeight = FontWeight.SemiBold)
        Text(
            if (receiverHasFreshIq) "Records come from CRC-valid DF17 messages received by the active pipeline."
            else "Showing retained receiver records only; no current live IQ status.",
            color = MaterialTheme.colorScheme.onSurfaceVariant,
        )
        if (aircraft.isEmpty()) {
            Card(colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
                Text("No aircraft records are currently tracked by the receiver pipeline.", Modifier.padding(16.dp))
            }
        } else {
            Text("${aircraft.size} aircraft shown · display limited to the 100 most recently seen", style = MaterialTheme.typography.bodySmall)
            aircraft.forEach { item ->
                Card(
                    modifier = Modifier.fillMaxWidth().clickable { onSelectAircraft(item) },
                    colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface),
                ) {
                    Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(5.dp)) {
                        Text(item.callsign ?: item.icaoHex, style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.SemiBold)
                        Text("ICAO ${item.icaoHex}", color = MaterialTheme.colorScheme.onSurfaceVariant)
                        if (item.hasValidPosition) Text("${item.latitudeDegrees}, ${item.longitudeDegrees} · ${item.positionSource}")
                        item.barometricAltitudeFeet?.let { Text("Barometric altitude: $it ft") }
                        Text("${item.validMessageCount} valid messages · last seen ${item.ageSeconds()} s ago")
                    }
                }
            }
        }
    }
}

@Composable
private fun AircraftDetailScreen(
    aircraft: AircraftUiModel?,
    onBack: () -> Unit,
    modifier: Modifier = Modifier,
) {
    Column(
        modifier = modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(20.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp),
    ) {
        OutlinedButton(onClick = onBack) { Text("BACK TO AIRCRAFT") }
        if (aircraft == null) {
            Text("Aircraft record expired or is no longer available.", color = MaterialTheme.colorScheme.onSurfaceVariant)
            return@Column
        }
        Text("AIRCRAFT DETAIL", style = MaterialTheme.typography.labelLarge, color = MaterialTheme.colorScheme.primary)
        Text(aircraft.callsign ?: aircraft.icaoHex, style = MaterialTheme.typography.headlineMedium, fontWeight = FontWeight.SemiBold)
        Card(colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
            Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                AircraftDetailRow("ICAO address", aircraft.icaoHex)
                aircraft.callsign?.let { AircraftDetailRow("Callsign", it) }
                if (aircraft.hasValidPosition) {
                    AircraftDetailRow("Latitude", "${aircraft.latitudeDegrees}°")
                    AircraftDetailRow("Longitude", "${aircraft.longitudeDegrees}°")
                    AircraftDetailRow("Position source", aircraft.positionSource ?: "Unknown")
                } else {
                    AircraftDetailRow("Position", "No valid CPR position decoded")
                }
                aircraft.barometricAltitudeFeet?.let { AircraftDetailRow("Barometric altitude", "$it ft") }
                aircraft.airborneSpeedKnots?.let {
                    AircraftDetailRow("Airborne speed", "${"%.1f".format(it)} kt · ${aircraft.airborneSpeedType ?: "type unavailable"}")
                }
                aircraft.airborneDirectionDegrees?.let { AircraftDetailRow("Airborne direction", "${"%.1f".format(it)}°") }
                aircraft.surfaceGroundSpeedKnots?.let {
                    val suffix = if (aircraft.surfaceGroundSpeedIsLowerBound) " or faster" else ""
                    AircraftDetailRow("Surface ground speed", "${"%.1f".format(it)} kt$suffix")
                }
                aircraft.surfaceGroundTrackDegrees?.let { AircraftDetailRow("Surface ground track", "${"%.1f".format(it)}° true") }
                aircraft.verticalRateFeetPerMinute?.let {
                    AircraftDetailRow("Vertical rate", "$it ft/min · ${aircraft.verticalRateSource ?: "source unavailable"}")
                }
                AircraftDetailRow("Valid messages", aircraft.validMessageCount.toString())
                AircraftDetailRow("Last seen", "${aircraft.ageSeconds()} s ago")
            }
        }
        Text("Only values present in decoded and tracked ADS-B messages are shown.", style = MaterialTheme.typography.bodySmall, color = MaterialTheme.colorScheme.onSurfaceVariant)
    }
}

@Composable
private fun LiveMapScreen(state: ReceiverUiState, modifier: Modifier = Modifier) {
    val positionedAircraft = state.aircraft.filter { it.hasValidPosition }
    Column(
        modifier = modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(20.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp),
    ) {
        Text("MAP", style = MaterialTheme.typography.labelLarge, color = MaterialTheme.colorScheme.primary)
        Text("Live positions", style = MaterialTheme.typography.headlineMedium, fontWeight = FontWeight.SemiBold)
        Card(colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
            Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
                Text("MAP PROVIDER NOT CONFIGURED", fontWeight = FontWeight.Bold)
                Text("No map tiles or map SDK are configured. The coordinates below are decoded CPR positions from tracked aircraft; no basemap is implied.", color = MaterialTheme.colorScheme.onSurfaceVariant)
            }
        }
        if (positionedAircraft.isEmpty()) {
            Text("No valid aircraft positions are currently available.", color = MaterialTheme.colorScheme.onSurfaceVariant)
        } else {
            positionedAircraft.forEach { item ->
                Card(colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
                    Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
                        Text(item.callsign ?: item.icaoHex, fontWeight = FontWeight.SemiBold)
                        Text("${item.latitudeDegrees}, ${item.longitudeDegrees} · ${item.positionSource}")
                        Text("Last seen ${item.ageSeconds()} s ago", color = MaterialTheme.colorScheme.onSurfaceVariant)
                    }
                }
            }
        }
    }
}

@Composable
private fun AircraftDetailRow(label: String, value: String) {
    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween) {
        Text(label, color = MaterialTheme.colorScheme.onSurfaceVariant)
        Text(value, fontWeight = FontWeight.Medium)
    }
}

@Composable
private fun StatusCard(title: String, value: String, detail: String, modifier: Modifier = Modifier) {
    Card(
        modifier = modifier,
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface),
    ) {
        Column(
            modifier = Modifier.fillMaxWidth().padding(14.dp),
            verticalArrangement = Arrangement.spacedBy(6.dp),
        ) {
            Text(title, style = MaterialTheme.typography.labelLarge, color = MaterialTheme.colorScheme.onSurfaceVariant)
            Text(value, style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.SemiBold)
            Text(detail, style = MaterialTheme.typography.bodySmall, color = MaterialTheme.colorScheme.onSurfaceVariant)
        }
    }
}

@Composable
private fun UnavailableScreen(title: String, message: String, modifier: Modifier = Modifier) {
    Column(
        modifier = modifier.fillMaxSize().padding(24.dp),
        verticalArrangement = Arrangement.Center,
        horizontalAlignment = Alignment.Start,
    ) {
        Text("NOT IMPLEMENTED", color = MaterialTheme.colorScheme.primary, style = MaterialTheme.typography.labelLarge)
        Spacer(Modifier.height(8.dp))
        Text(title, style = MaterialTheme.typography.headlineMedium, fontWeight = FontWeight.SemiBold)
        Spacer(Modifier.height(12.dp))
        Text(message, color = MaterialTheme.colorScheme.onSurfaceVariant)
    }
}
