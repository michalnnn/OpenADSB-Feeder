# OpenADSB Feeder v0.1.0-alpha.1

This is the first public alpha of OpenADSB Feeder. It is an evaluation build of an evolving multiplatform ADS-B receiver project, not a production feeder release.

## Android APK

- File: `OpenADSB-Feeder-0.1.0-alpha.1-android.apk`
- Application ID: `org.openadsb.feeder`
- Android `versionCode`: 1
- Android `versionName`: `0.1.0-alpha.1`
- Minimum Android version: Android 8.0 / API 26
- Build variant: debug, debug-signed
- SHA-256: `B2219A920033BD18B4B0299DBC5233EA1660C11A6139713679F20ECBCCB8D8C0`

Download the APK asset from the GitHub Releases page and install it with Android's package installer. Allow notification permission when starting the receiver service. This debug APK is intended for evaluation, not Play Store or production distribution.

## Included

- Android dashboard and foreground receiver service.
- External network `rtl_tcp` endpoint settings and receiver status/error/counter display.
- JNI integration with the shared C++17 core, plus bounded aircraft rows for the list/detail data path.
- Explicit no-map-provider state. No basemap is bundled.
- Shared core support for a partial set of CRC-checked DF17 fields, CPR, selected velocity fields, tracking and unsigned 8-bit interleaved I/Q processing.

## Verification

- Windows Release CMake build: passed.
- Windows CTest: 3/3 passed.
- Android NDK build: passed for arm64-v8a, armeabi-v7a, x86 and x86_64.
- Android debug APK build: passed.
- Android instrumentation: 8/8 passed on Android 17 / API 37 emulator.
- Public raw-IQ fixture replay: 142 CRC-valid DF17 frames and one tracked aircraft.
- License notice check: passed.
- Android lint: completed with 6 warnings and 0 errors. JVM unit test task has no test sources.

## Known limitations

- Live RTL-SDR reception was not hardware-verified in this release. No external `rtl_tcp` source was connected during the Android runtime check; the receiver correctly remained in reconnecting state with zero IQ counters and no LIVE status.
- Android direct USB SDR support is not implemented. `rtl_tcp` must be installed and run separately; it is not bundled.
- The available local IQ capture replay produced zero CRC-valid DF17 frames.
- This project implements partial ADS-B/Mode S coverage. DF18 and complete Mode S decoding are not supported.
- No map provider/basemap is configured.
- Linux/macOS UI builds, Qt desktop integration and web administration are not release-ready.
- `rtl_tcp` uses unauthenticated, unencrypted TCP. Use only a trusted, restricted network; this project does not bundle it or make a legal conclusion about its separate license.

Project-authored material is MIT-licensed. The raw-IQ fixture retains its BSD-3-Clause notice. See `LICENSES.md`.
