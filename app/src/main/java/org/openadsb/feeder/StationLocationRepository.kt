package org.openadsb.feeder

import android.content.ContentValues
import android.content.Context
import android.database.sqlite.SQLiteDatabase
import android.database.sqlite.SQLiteOpenHelper
import android.database.sqlite.SQLiteException

data class StationConfiguration(
    val name: String,
    val latitudeDegrees: Double,
    val longitudeDegrees: Double,
    val altitudeMeters: Double?,
    val source: String,
    val userVerified: Boolean,
)

data class StationSaveResult(
    val station: StationConfiguration? = null,
    val errorMessage: String? = null,
)

class StationLocationRepository(
    context: Context,
    databaseName: String = "openadsb_feeder.db",
    private val coreStationValidator: (
        Double,
        Double,
        Boolean,
        Double,
        Boolean,
        Double,
    ) -> Boolean = { latitude, longitude, hasAltitude, altitude, hasAccuracy, accuracy ->
        NativeBridge.nativeValidateStation(
            latitude,
            longitude,
            hasAltitude,
            altitude,
            hasAccuracy,
            accuracy,
        )
    },
) : AutoCloseable {
    private val database = StationDatabase(context.applicationContext, databaseName)

    fun load(): StationConfiguration? {
        val db = database.readableDatabase
        db.query(
            "station",
            arrayOf("name", "latitude_deg", "longitude_deg", "altitude_m", "source", "user_verified"),
            "id = 1",
            null,
            null,
            null,
            null,
        ).use { cursor ->
            if (!cursor.moveToFirst()) return null
            val altitudeIndex = cursor.getColumnIndexOrThrow("altitude_m")
            return StationConfiguration(
                name = cursor.getString(cursor.getColumnIndexOrThrow("name")),
                latitudeDegrees = cursor.getDouble(cursor.getColumnIndexOrThrow("latitude_deg")),
                longitudeDegrees = cursor.getDouble(cursor.getColumnIndexOrThrow("longitude_deg")),
                altitudeMeters = if (cursor.isNull(altitudeIndex)) null else cursor.getDouble(altitudeIndex),
                source = cursor.getString(cursor.getColumnIndexOrThrow("source")),
                userVerified = cursor.getInt(cursor.getColumnIndexOrThrow("user_verified")) == 1,
            )
        }
    }

    fun saveManual(
        name: String,
        latitudeText: String,
        longitudeText: String,
        altitudeText: String,
        userConfirmed: Boolean,
    ): StationSaveResult {
        val cleanName = name.trim()
        if (cleanName.isEmpty() || cleanName.length > 120) {
            return StationSaveResult(errorMessage = "Enter a station name up to 120 characters.")
        }
        if (!userConfirmed) {
            return StationSaveResult(errorMessage = "Confirm that these coordinates match the antenna location.")
        }

        val latitude = latitudeText.trim().toDoubleOrNull()
        if (latitude == null || !latitude.isFinite() || latitude !in -90.0..90.0) {
            return StationSaveResult(errorMessage = "Latitude must be between -90 and 90 degrees.")
        }
        val longitude = longitudeText.trim().toDoubleOrNull()
        if (longitude == null || !longitude.isFinite() || longitude !in -180.0..180.0) {
            return StationSaveResult(errorMessage = "Longitude must be between -180 and 180 degrees.")
        }
        val altitudeInput = altitudeText.trim()
        val altitude = if (altitudeInput.isEmpty()) {
            null
        } else {
            altitudeInput.toDoubleOrNull()?.takeIf { it.isFinite() }
                ?: return StationSaveResult(errorMessage = "Altitude must be a finite number of metres or left blank.")
        }
        val coreAccepted = try {
            coreStationValidator(
                latitude,
                longitude,
                altitude != null,
                altitude ?: 0.0,
                false,
                0.0,
            )
        } catch (_: LinkageError) {
            return StationSaveResult(errorMessage = "The shared native core is unavailable; station was not saved.")
        } catch (_: RuntimeException) {
            return StationSaveResult(errorMessage = "The shared native core could not validate this station.")
        }
        if (!coreAccepted) {
            return StationSaveResult(errorMessage = "The shared core rejected these station coordinates.")
        }

        val station = StationConfiguration(
            name = cleanName,
            latitudeDegrees = latitude,
            longitudeDegrees = longitude,
            altitudeMeters = altitude,
            source = "MANUAL",
            userVerified = true,
        )
        return try {
            val db = database.writableDatabase
            val values = ContentValues().apply {
                put("id", 1)
                put("name", station.name)
                put("latitude_deg", station.latitudeDegrees)
                put("longitude_deg", station.longitudeDegrees)
                if (station.altitudeMeters == null) putNull("altitude_m") else put("altitude_m", station.altitudeMeters)
                put("source", station.source)
                put("user_verified", 1)
            }
            db.beginTransaction()
            try {
                if (db.update("station", values, "id = 1", null) == 0) {
                    db.insertOrThrow("station", null, values)
                }
                db.setTransactionSuccessful()
            } finally {
                db.endTransaction()
            }
            StationSaveResult(station = station)
        } catch (_: SQLiteException) {
            StationSaveResult(errorMessage = "Station could not be saved to the local database.")
        }
    }

    override fun close() = database.close()

    private class StationDatabase(context: Context, databaseName: String) : SQLiteOpenHelper(context, databaseName, null, 1) {
        override fun onCreate(db: SQLiteDatabase) {
            db.execSQL(
                """CREATE TABLE station (
                    id INTEGER NOT NULL PRIMARY KEY CHECK (id = 1),
                    name TEXT NOT NULL CHECK (length(name) BETWEEN 1 AND 120),
                    latitude_deg REAL NOT NULL CHECK (latitude_deg BETWEEN -90.0 AND 90.0),
                    longitude_deg REAL NOT NULL CHECK (longitude_deg BETWEEN -180.0 AND 180.0),
                    altitude_m REAL,
                    source TEXT NOT NULL CHECK (source = 'MANUAL'),
                    user_verified INTEGER NOT NULL CHECK (user_verified IN (0, 1))
                )""".trimIndent(),
            )
        }

        override fun onUpgrade(db: SQLiteDatabase, oldVersion: Int, newVersion: Int) {
            if (oldVersion != newVersion) {
                throw IllegalStateException("A station database migration is required.")
            }
        }
    }
}
