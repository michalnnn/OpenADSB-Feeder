package org.openadsb.feeder

/** Build/JNI smoke hook only; not an SDR operation. */
object NativeBridge {
    init { System.loadLibrary("openadsb_native") }
    external fun nativeSelfTest(): Int
}
