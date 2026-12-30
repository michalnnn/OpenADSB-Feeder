package org.openadsb.feeder

import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import org.junit.After
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith

@RunWith(AndroidJUnit4::class)
class StationLocationRepositoryTest {
    private val context = InstrumentationRegistry.getInstrumentation().targetContext
    private val databaseName = "station_repository_test.db"

    @After
    fun removeTestDatabase() {
        context.deleteDatabase(databaseName)
    }

    @Test
    fun manualSaveRequiresExplicitConfirmationAndValidCoordinates() {
        val repository = StationLocationRepository(context, databaseName)
        try {
            val unconfirmed = repository.saveManual("Home", "50.0", "14.0", "250", false)
            assertNotNull(unconfirmed.errorMessage)
            assertNull(repository.load())

            val invalidLatitude = repository.saveManual("Home", "91.0", "14.0", "", true)
            assertNotNull(invalidLatitude.errorMessage)
            assertNull(repository.load())
        } finally {
            repository.close()
        }
    }

    @Test
    fun manualStationPersistsAndLoadsAsUserVerified() {
        val repository = StationLocationRepository(context, databaseName)
        try {
            val result = repository.saveManual("Home antenna", "50.0", "14.0", "250", true)
            assertNull(result.errorMessage)
            assertNotNull(result.station)
            assertEquals("MANUAL", result.station?.source)
            assertTrue(result.station?.userVerified == true)

            val stored = repository.load()
            assertNotNull(stored)
            assertEquals("Home antenna", stored?.name)
            assertEquals(50.0, stored?.latitudeDegrees ?: Double.NaN, 0.000001)
            assertEquals(14.0, stored?.longitudeDegrees ?: Double.NaN, 0.000001)
            assertEquals(250.0, stored?.altitudeMeters ?: Double.NaN, 0.000001)
            assertEquals("MANUAL", stored?.source)
            assertTrue(stored?.userVerified == true)
        } finally {
            repository.close()
        }
    }

    @Test
    fun nativeCoreLinkFailureReturnsAnErrorWithoutSaving() {
        val repository = StationLocationRepository(
            context,
            databaseName,
            coreStationValidator = { _, _, _, _, _, _ -> throw UnsatisfiedLinkError("test failure") },
        )
        try {
            val result = repository.saveManual("Home antenna", "50.0", "14.0", "", true)
            assertNotNull(result.errorMessage)
            assertNull(result.station)
            assertNull(repository.load())
        } finally {
            repository.close()
        }
    }
}
