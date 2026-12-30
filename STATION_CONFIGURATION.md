# Station configuration status

## Implemented in shared C++ core and Android app

`openadsb::StationLocation` models the station name and description, coordinates, optional altitude, location source (`Manual`, `DeviceGps`, `MapSelection` or `SystemLocation`), optional horizontal accuracy and a user-verification flag. Validation checks finite latitude/longitude and geographic ranges, finite optional altitude, and finite non-negative accuracy.

The core provides great-circle distance and initial bearing. Distance ignores altitude. Bearing is clockwise from north and is undefined for the same point. Invalid inputs return no result instead of fabricating coordinates.

Android provides manual entry and persists one station in a private local SQLite table. A save requires the user to confirm that the entered position matches the antenna. Kotlin checks text/ranges and the shared C++ core repeats numeric validation through JNI before save. The stored source is `MANUAL` and the row is marked user-verified.

## Not yet implemented

There is no GPS permission flow, map picker, desktop form, altitude terrain validation, shared/core persistence or automatic source switching. No device GPS location is read. Station data stays on this Android app installation; no backup/export or migration beyond the initial schema is implemented. Manual settings have source-level instrumented tests, but these tests have not run because no Android test device/emulator is available.

## Tests

Hardware-independent C++ tests cover boundaries, non-finite values, equatorial distance and cardinal bearing. Build/run them using `BUILDING.md`; they have not been executed in the current Windows environment because CMake and a C++ compiler are unavailable.
