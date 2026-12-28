package org.openadsb.feeder

import android.app.Service
import android.content.Intent
import android.os.IBinder

/** Lifecycle placeholder. SDR reception is intentionally not implemented in Stage 0. */
class ReceiverService : Service() {
    override fun onBind(intent: Intent?): IBinder? = null
}
