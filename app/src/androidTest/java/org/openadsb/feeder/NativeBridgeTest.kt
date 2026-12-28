package org.openadsb.feeder

import androidx.test.ext.junit.runners.AndroidJUnit4
import org.junit.Assert.assertEquals
import org.junit.Test
import org.junit.runner.RunWith

@RunWith(AndroidJUnit4::class)
class NativeBridgeTest {
    @Test fun nativeSelfTestReturnsMarker() {
        assertEquals(0xAD5B, NativeBridge.nativeSelfTest())
    }
}
