package org.openadsb.feeder

import androidx.test.ext.junit.runners.AndroidJUnit4
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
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
}
