package org.openadsb.feeder

/** JNI boundary for the shared decoder and the external rtl_tcp receiver session. */
object NativeBridge {
    private val loadFailure: String? = try {
        System.loadLibrary("openadsb_native")
        null
    } catch (_: LinkageError) {
        "The shared native library is unavailable."
    } catch (_: SecurityException) {
        "Android blocked loading the shared native library."
    }

    val isAvailable: Boolean
        get() = loadFailure == null

    val unavailableMessage: String
        get() = loadFailure ?: ""

    external fun nativeSelfTest(): Int
    external fun nativeValidateStation(
        latitudeDegrees: Double,
        longitudeDegrees: Double,
        hasAltitude: Boolean,
        altitudeMeters: Double,
        hasAccuracy: Boolean,
        accuracyMeters: Double,
    ): Boolean

    external fun nativeCreateSession(host: String, port: Int): Long
    external fun nativeConfigureSession(
        handle: Long,
        centerFrequencyHz: Long,
        sampleRateHz: Int,
        agcEnabled: Boolean,
        hasGain: Boolean,
        gainDb: Double,
    ): Boolean
    external fun nativeStartSession(handle: Long): Boolean
    external fun nativeStopSession(handle: Long): Boolean
    external fun nativeDestroySession(handle: Long): Boolean
    /** Fields: phase, connected, blocks, samples, preambles, candidates, CRC, decoded, aircraft, sample-age-ms. */
    external fun nativeGetSnapshot(handle: Long): LongArray?
    /** Flat rows (16 strings each), newest aircraft first; empty fields mean the source field is unavailable. */
    external fun nativeGetAircraftRows(handle: Long): Array<String>?
    external fun nativeGetLastError(handle: Long): String
}
