package org.openadsb.feeder

import android.app.Service
import android.content.Intent
import android.os.IBinder

/** Lifecycle-only placeholder; no receiver loop or foreground notification is implemented. */
class ReceiverService : Service() {
    override fun onBind(intent: Intent?): IBinder? = null
}
