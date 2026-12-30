package org.openadsb.feeder

/** Shared-core smoke and station validation hooks; no SDR operation. */
object NativeBridge {
    init { System.loadLibrary("openadsb_native") }
    external fun nativeSelfTest(): Int
    external fun nativeValidateStation(
        latitudeDegrees: Double,
        longitudeDegrees: Double,
        hasAltitude: Boolean,
        altitudeMeters: Double,
        hasAccuracy: Boolean,
        accuracyMeters: Double,
    ): Boolean
}
