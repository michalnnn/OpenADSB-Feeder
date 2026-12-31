package org.openadsb.feeder

data class AircraftUiModel(
    val icaoHex: String,
    val callsign: String?,
    val latitudeDegrees: Double?,
    val longitudeDegrees: Double?,
    val barometricAltitudeFeet: Int?,
    val airborneSpeedKnots: Double?,
    val airborneSpeedType: String?,
    val airborneDirectionDegrees: Double?,
    val surfaceGroundSpeedKnots: Double?,
    val surfaceGroundSpeedIsLowerBound: Boolean,
    val surfaceGroundTrackDegrees: Double?,
    val verticalRateFeetPerMinute: Int?,
    val verticalRateSource: String?,
    val positionSource: String?,
    val lastSeenMs: Long,
    val validMessageCount: Long,
) {
    val hasValidPosition: Boolean
        get() = latitudeDegrees != null && longitudeDegrees != null

    fun ageSeconds(nowMs: Long = System.currentTimeMillis()): Long =
        ((nowMs - lastSeenMs).coerceAtLeast(0L)) / 1_000L

    companion object {
        const val NATIVE_FIELD_COUNT = 16

        fun fromNativeRows(rows: Array<String>): List<AircraftUiModel>? {
            if (rows.size % NATIVE_FIELD_COUNT != 0) return null
            return rows.asList().chunked(NATIVE_FIELD_COUNT).mapNotNull { fields ->
                val icao = fields[0]
                val lastSeen = fields[13].toLongOrNull() ?: return@mapNotNull null
                val messageCount = fields[14].toLongOrNull() ?: return@mapNotNull null
                if (!icao.matches(Regex("[0-9A-F]{6}")) || lastSeen < 0L || messageCount < 0L) {
                    return@mapNotNull null
                }

                val rawLatitude = fields[2].toDoubleOrNull()?.takeIf { it.isFinite() && it in -90.0..90.0 }
                val rawLongitude = fields[3].toDoubleOrNull()?.takeIf { it.isFinite() && it in -180.0..180.0 }
                val hasValidPosition = rawLatitude != null && rawLongitude != null && fields[12] in setOf("airborne", "surface")
                fun finiteDouble(index: Int): Double? =
                    fields[index].toDoubleOrNull()?.takeIf { it.isFinite() }

                AircraftUiModel(
                    icaoHex = icao,
                    callsign = fields[1].takeIf { it.isNotBlank() },
                    latitudeDegrees = if (hasValidPosition) rawLatitude else null,
                    longitudeDegrees = if (hasValidPosition) rawLongitude else null,
                    barometricAltitudeFeet = fields[4].toIntOrNull(),
                    airborneSpeedKnots = finiteDouble(5),
                    airborneSpeedType = fields[6].takeIf { it in setOf("ground", "ias", "tas") },
                    airborneDirectionDegrees = finiteDouble(7)?.takeIf { it in 0.0..<360.0 },
                    surfaceGroundSpeedKnots = finiteDouble(8)?.takeIf { it >= 0.0 },
                    surfaceGroundSpeedIsLowerBound = fields[15] == "1",
                    surfaceGroundTrackDegrees = finiteDouble(9)?.takeIf { it in 0.0..<360.0 },
                    verticalRateFeetPerMinute = fields[10].toIntOrNull(),
                    verticalRateSource = fields[11].takeIf { it in setOf("gnss", "barometric") },
                    positionSource = fields[12].takeIf { hasValidPosition },
                    lastSeenMs = lastSeen,
                    validMessageCount = messageCount,
                )
            }
        }
    }
}

data class ReceiverConfig(
    val host: String = "127.0.0.1",
    val port: Int = 1234,
    val centerFrequencyHz: Long = 1_090_000_000L,
    val sampleRateHz: Int = 2_000_000,
    val agcEnabled: Boolean = true,
    val gainDb: Double? = null,
)

enum class ReceiverPhase(val nativeValue: Long) {
    IDLE(0L),
    CONNECTING(1L),
    STREAMING(2L),
    RECONNECTING(3L),
    STOPPING(4L),
    ERROR(5L),
}

data class ReceiverUiState(
    val phase: ReceiverPhase = ReceiverPhase.IDLE,
    val connected: Boolean = false,
    val acceptedIqBlocks: Long = 0L,
    val processedIqSamples: Long = 0L,
    val preambleCandidates: Long = 0L,
    val candidateFrames: Long = 0L,
    val crcValidDf17Frames: Long = 0L,
    val decodedMessages: Long = 0L,
    val trackedAircraft: Long = 0L,
    val lastSampleAgeMs: Long = Long.MAX_VALUE,
    val lastError: String? = null,
    val aircraft: List<AircraftUiModel> = emptyList(),
) {
    val hasFreshIq: Boolean
        get() = phase == ReceiverPhase.STREAMING && connected &&
            processedIqSamples > 0L && lastSampleAgeMs in 0L..2_000L

    companion object {
        const val NATIVE_FIELD_COUNT = 10

        fun fromNative(
            fields: LongArray,
            error: String?,
            aircraftRows: Array<String>? = null,
            previousAircraft: List<AircraftUiModel> = emptyList(),
        ): ReceiverUiState? {
            if (fields.size != NATIVE_FIELD_COUNT) return null
            val phase = ReceiverPhase.values().firstOrNull { it.nativeValue == fields[0] } ?: return null
            fun count(index: Int) = fields[index].coerceAtLeast(0L)
            return ReceiverUiState(
                phase = phase,
                connected = fields[1] != 0L,
                acceptedIqBlocks = count(2),
                processedIqSamples = count(3),
                preambleCandidates = count(4),
                candidateFrames = count(5),
                crcValidDf17Frames = count(6),
                decodedMessages = count(7),
                trackedAircraft = count(8),
                lastSampleAgeMs = count(9),
                lastError = error?.takeIf { it.isNotBlank() },
                aircraft = aircraftRows?.let { AircraftUiModel.fromNativeRows(it) } ?: previousAircraft,
            )
        }
    }
}
