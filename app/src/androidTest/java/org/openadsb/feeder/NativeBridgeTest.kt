package org.openadsb.feeder

import androidx.test.ext.junit.runners.AndroidJUnit4
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith

@RunWith(AndroidJUnit4::class)
class NativeBridgeTest {
    @Test fun nativeCoreLocationLinkSelfTestReturnsMarker() {
        assertEquals(0xAD5B, NativeBridge.nativeSelfTest())
    }

    @Test fun nativeCoreValidatesStationCoordinates() {
        assertTrue(NativeBridge.nativeValidateStation(50.0, 14.0, false, 0.0, false, 0.0))
        assertFalse(NativeBridge.nativeValidateStation(91.0, 14.0, false, 0.0, false, 0.0))
    }

    @Test fun receiverSessionRejectsInvalidHandlesAndCleansUpRepeatedly() {
        assertFalse(NativeBridge.nativeStartSession(0L))
        assertFalse(NativeBridge.nativeStopSession(-1L))
        assertFalse(NativeBridge.nativeDestroySession(987654321L))

        val handle = NativeBridge.nativeCreateSession("127.0.0.1", 1234)
        assertTrue(handle > 0L)
        assertFalse(NativeBridge.nativeConfigureSession(handle, 0L, 2_000_000, true, false, 0.0))
        assertTrue(NativeBridge.nativeConfigureSession(handle, 1_090_000_000L, 2_000_000, true, false, 0.0))
        assertNotNull(NativeBridge.nativeGetSnapshot(handle))
        assertTrue(NativeBridge.nativeStopSession(handle))
        assertTrue(NativeBridge.nativeStopSession(handle))
        assertTrue(NativeBridge.nativeDestroySession(handle))
        assertFalse(NativeBridge.nativeStartSession(handle))
        assertNull(NativeBridge.nativeGetSnapshot(handle))
        assertNull(NativeBridge.nativeGetAircraftRows(handle))
    }

    @Test fun aircraftRowsAreBoundedAndEmptyBeforeIqArrives() {
        val handle = NativeBridge.nativeCreateSession("127.0.0.1", 1234)
        assertTrue(handle > 0L)
        assertTrue(NativeBridge.nativeConfigureSession(handle, 1_090_000_000L, 2_000_000, true, false, 0.0))
        val rows = NativeBridge.nativeGetAircraftRows(handle)
        assertNotNull(rows)
        assertEquals(0, rows?.size)
        assertTrue(NativeBridge.nativeDestroySession(handle))
    }

    @Test fun aircraftParserShowsOnlyValidDecodedCoordinates() {
        val now = System.currentTimeMillis().toString()
        val valid = arrayOf(
            "4840D6", "KLM1023", "52.265780", "3.938913", "38000", "159.2", "ground", "182.88",
            "", "", "-832", "gnss", "airborne", now, "4", "0",
        )
        val aircraft = AircraftUiModel.fromNativeRows(valid)?.single()
        assertNotNull(aircraft)
        assertEquals("KLM1023", aircraft?.callsign)
        assertEquals(52.265780, aircraft?.latitudeDegrees!!, 0.000001)
        assertEquals(3.938913, aircraft.longitudeDegrees!!, 0.000001)
        assertEquals(38000, aircraft.barometricAltitudeFeet)

        val invalidPosition = valid.copyOf().apply { this[2] = "91.0" }
        val rejectedPosition = AircraftUiModel.fromNativeRows(invalidPosition)?.single()
        assertNotNull(rejectedPosition)
        assertEquals(false, rejectedPosition?.hasValidPosition)
    }
}
