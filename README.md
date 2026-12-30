# OpenADSB Feeder

**OpenADSB Feeder** is an independent, open-source project for receiving ADS-B aircraft broadcasts with RTL-SDR hardware and exposing aircraft data locally. The initial hardware target is the RTL-SDR Blog V4 (R828D). The project does not use Flightradar24 proprietary code or undocumented protocols.

> **Development status:** early foundation. The C++ core has station-location validation/geodesics, partial CRC-checked DF17 decoding including surface fields and type-code 19 velocity, airborne and reference-based surface CPR resolution, a bounded aircraft tracker and a streaming 2 MS/s magnitude/PPM path for complex IQ blocks. Windows Release x64 core build and CTest passed, including replay of a public IQ fixture; see the Etapa 1.5 report. Android has a clearly marked demo dashboard and manual, user-confirmed station entry saved locally in SQLite. Its CMake source links the shared core, but the APK/JNI build has not been verified in the current environment. A Qt desktop shell can replay raw unsigned 8-bit IQ files through the shared core, but is unbuilt; there is no SDR backend, USB capture, timing/frequency recovery, full ADS-B coverage, GPS/map data source, web server or network output.

## Project goals

- A portable C++17 core with a partial DF17 decoder for CRC-checked identification, airborne position/Q-bit altitude, surface movement/track/CPR and type-code 19 velocity, plus airborne and reference-based surface CPR and aircraft tracking. DF18 and complete Mode S coverage are not implemented.
- Separate SDR/USB adapters for Android, Windows, Linux and macOS.
- A native Android app using Kotlin, Jetpack Compose, Android USB Host API, a foreground service and JNI.
- A Qt 6 desktop UI for Windows 10/11, Linux and macOS.
- A local HTTP/REST and WebSocket interface that shares desktop application services with the Qt UI.
- Standard local outputs such as Beast TCP, SBS1/BaseStation and JSON; a documented AVR TCP compatibility profile is planned for supported feeder software.
- MIT-licensed project code, with third-party licenses preserved and reviewed before adding dependencies.

## Platform status

| Platform | Planned interface | Current status |
|---|---|---|
| Android | Kotlin + Compose + JNI | Demo dashboard, manual station settings/SQLite, source-level JNI validation and shared CMake core link; Android build and device execution not verified, no USB/SDR reception |
| Windows 10/11 | Qt 6 desktop + optional local web UI | Qt shell source and shared C++ core target; no SDR backend; build not verified |
| Linux | Qt 6 desktop + optional local web UI | Qt shell source and shared C++ core target; no SDR backend; build not verified |
| macOS | Qt 6 desktop + optional local web UI | Qt shell source and shared C++ core target; no SDR backend; build not verified |
| Shared decoder | C++17 | Partial DF17 parsing, CPR, tracker and 2 MS/s IQ demodulation; Windows Release x64 build and CTest verified in Etapa 1.5 |

See [platform support](docs/PLATFORM_SUPPORT.md), [architecture](ARCHITECTURE.md), and the [Stage 1.0 report](ETAPA_1_0_REPORT.md). For current validation and platform limits, see [test results](TEST_RESULTS.md), [multiplatform readiness](MULTIPLATFORM_READINESS_REPORT.md), [SDR compatibility](SDR_COMPATIBILITY_MATRIX.md), and the [GitHub readiness checklist](GITHUB_READINESS_CHECKLIST.md).

## Repository layout

```text
app/                 Android Gradle project (current demo)
core/                Shared C++17 decoder, CPR, tracker, IQ and station core
sdr/include/         Platform-neutral SDR contract; no backend yet
sdr/adapters/        Platform-specific SDR backends (planned)
services/            Shared application services (planned)
desktop/qt/          Optional Qt 6 desktop shell linked to the shared core
web/                 Browser UI (planned)
tests/core/          Hardware-independent decoder, CPR, tracker and IQ tests
docs/                Architecture, API, USB and platform decisions
.github/workflows/   CI configuration
```

The desktop shell is an initial implementation, not a complete receiver. Android source stays under `app/`; other planned folders do not imply working features.

## Build status

The repository has no Gradle Wrapper. GitHub Actions provisions Gradle 8.9 directly with the official Gradle setup action. The current Windows environment has MSVC/CMake and has verified the shared C++ core, but has no Java, Gradle, Android SDK/NDK or ADB, so no local Android build or device test has been verified.

Once the environment is ready, run the Android checks with Gradle 8.9:

```powershell
gradle --no-daemon assembleDebug :app:externalNativeBuildDebug
```

The workflow is configured to run the unit-test/lint Gradle tasks and compile the instrumentation APK; executing instrumentation tests still requires a connected device or emulator. For standalone C++ core build and tests, see [BUILDING.md](BUILDING.md). Current Android limitations and exact results are in [ETAPA_1_6_REPORT.md](ETAPA_1_6_REPORT.md). SDR support and station configuration status are documented in [SDR_SUPPORT.md](SDR_SUPPORT.md) and [STATION_CONFIGURATION.md](STATION_CONFIGURATION.md).

## License

Project-authored material is licensed under the [MIT License](LICENSE). Third-party dependencies may carry different terms; see [LICENSES.md](LICENSES.md). No SDR library has been selected or bundled.

## Contributing and security

Read [CONTRIBUTING.md](CONTRIBUTING.md) before submitting changes. Report vulnerabilities according to [SECURITY.md](SECURITY.md). Do not commit credentials, signing keys, private receiver data, or generated binaries.
