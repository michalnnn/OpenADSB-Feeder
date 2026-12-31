# Changelog

All notable changes to OpenADSB Feeder are recorded here. This project is in early alpha; APIs and behavior may change.

## [0.1.0-alpha.1] - 2026-12-31

### Added

- Initial public alpha release of the multiplatform project foundation.
- Android receiver service and UI connected to the shared C++17 core through JNI.
- External network `rtl_tcp` receiver configuration, connection state, errors and IQ counters on Android.
- Bounded decoded-aircraft rows, list/detail UI, and an honest map-provider empty state.
- Shared core support for selected CRC-checked DF17 fields, CPR, velocity fields, aircraft tracking and unsigned 8-bit I/Q processing.
- Windows CMake/CTest coverage and Android NDK builds for four ABIs.

### Verification

- Windows Release CMake build and CTest: 3/3 tests passed.
- Android instrumentation on Android 17 emulator: 8/8 tests passed.
- Public raw-IQ fixture replay: 142 CRC-valid DF17 messages and one tracked aircraft.
- Live RTL-SDR reception was not hardware-verified. The available local capture replay yielded zero CRC-valid DF17 frames.
- Android lint completed with six warnings; Android JVM unit tests currently have no sources.

### Limitations

- Android direct USB SDR reception, map tiles, complete Mode S coverage, Linux/macOS UI validation and production signing are not included.
- This release APK is debug-signed and intended for evaluation only.
