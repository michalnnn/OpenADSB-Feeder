# Etapa 1.0 report — platform foundation

## Audit baseline

- Branch: `develop`, at baseline commit `f006328` before these local changes. The working tree was clean at the start of this task.
- Gradle root uses Android Gradle Plugin 8.7.3 and Kotlin 2.0.21. `app/build.gradle.kts` targets Android API 35, CMake 3.22.1 and Java/Kotlin JVM 17. Gradle CI provisions Gradle 8.9, JDK 17, Build Tools 34.0.0, NDK 27.0.12077973 and Android SDK Platform 35.
- `settings.gradle.kts` includes only the Android app. The Android screen is a demo, `ReceiverService` has no receive behavior, and JNI provides a smoke marker. Before this work, CMake built only that JNI source; core, device backend, persistence, decoder, service, Qt and web implementation were absent.
- No changes were made to `LICENSE` or application dependencies. Android UI navigation/demo behavior changed as documented below; no receiver, USB, GPS or network behavior was added. No third-party library was added.

## Implemented

- Added a standalone C++17 `openadsb_core` CMake target with a station-location domain type. It validates finite/ranged latitude and longitude, finite optional altitude, and finite non-negative accuracy. It includes great-circle distance and initial bearing calculations, with invalid/undefined values reported as `std::nullopt`.
- Added partial DF17 handling: 112-bit Mode S CRC syndrome validation, ICAO/type-code extraction, identification callsign for type codes 1–4, Q-bit barometric altitude and raw airborne CPR fields. This is not IQ demodulation, global CPR resolution or a complete ADS-B decoder.
- Added a platform-neutral SDR backend/device contract with configuration, sample block, lifecycle, result and error types. This is an interface only; it does not discover, open or receive from hardware.
- Added deterministic CMake tests for location validation, equatorial distance, cardinal bearings and invalid inputs.
- Added known-vector DF17 CRC, ICAO, type-code and callsign checks plus CRC corruption rejection to the CMake test executable. The C++ test source has not yet been compiled or run.
- Wired the Android CMake project to add and link the shared core and the SDR API include target. Updated the existing JNI smoke function to call station validation before returning its existing marker, so the native link requires a real core symbol. The marker result is unchanged.
- Reworked the Android demo into a dark dashboard with receiver/device/status cards and Dashboard/Live map/Aircraft/Setup navigation. All telemetry is explicitly labeled demo/unavailable; demo controls only change local UI state. The other screens disclose missing functionality.
- Implemented manual Android station setup backed by a private SQLite table. Saving requires valid coordinates and explicit user confirmation that the values match the antenna; parsed values are validated by the shared C++ core through JNI before persistence. Added instrumented repository/native validation tests; they were not run.
- Added a GitHub Actions CMake test job for Ubuntu, Windows and macOS. It is configured but has not yet run on GitHub.
- Recorded the official FR24 feeder manual's documented Linux platform and Beast TCP/AVR TCP input facts in `INTEGRATIONS.md`; this project implements no FR24 adapter and no Android feeder compatibility is claimed.
- Updated architecture, platform, contributor, security and build status documentation, and added `BUILDING.md`, `SDR_SUPPORT.md`, `STATION_CONFIGURATION.md`, `WEB_ADMINISTRATION.md`, `API.md` and `INTEGRATIONS.md`.

## Status and verification

| Area | Status | Evidence / limit |
|---|---|---|
| Station domain and geodesic functions | IMPLEMENTED | C++ source and deterministic test cases are present |
| DF17 CRC and selected field extraction | IMPLEMENTED (source only) | Known-vector, altitude/raw CPR and corruption tests are written; C++ build/tests NOT RUN |
| SDR API | IMPLEMENTED (contract only) | Abstract backend/device declarations; no concrete backend |
| Android CMake link to core | IMPLEMENTED | JNI smoke method calls station validation; CMake source path resolves to repository `core/`; not built locally |
| Android demo dashboard/navigation | IMPLEMENTED (demo UI only) | Compose source updated; no Android build was available |
| Manual station settings/SQLite | IMPLEMENTED (source only) | Private station table, explicit user confirmation, shared-core JNI validation and instrumentation tests; tests NOT RUN |
| C++ core build/tests | NOT RUN | CMake, CTest and a C++ compiler are unavailable in this Windows environment |
| Android Gradle build/instrumented test | NOT RUN | Java, Gradle and local Android SDK tools are unavailable; no device/emulator test attempted |
| Git whitespace check | PASS | `git diff --check` completed with no whitespace errors; Git printed only LF-to-CRLF conversion notices |
| SDR hardware | NOT RUN | No backend or hardware receive path exists |
| Android USB, GPS and map selection | PLANNED | No permission flow, GPS source or map picker exists |
| Complete ADS-B decode/CPR/tracking | PLANNED | No IQ processing or complete Mode S decoder exists |
| Web/API/authentication, desktop/Qt, output integrations | PLANNED | No implementation or service dependencies added |

The absence of local build tools is the reason no CMake or Android build result is claimed. The configured CI jobs will provide the first automated remote build evidence when run.

## Licenses

The project MIT license remains unchanged. No dependency was added, no Android SDK/third-party library license was accepted, and no SDR backend was selected. SDRplay SDK, RTL-SDR, libusb, SoapySDR, Qt modules and map providers still require their previously documented license and distribution review before adoption.

## Modified and added files

This list covers the Stage 1.0 implementation above; later master-mission reports are tracked separately.

- `.github/workflows/android.yml`
- `ARCHITECTURE.md`
- `app/src/main/java/org/openadsb/feeder/MainActivity.kt`
- `app/src/main/java/org/openadsb/feeder/StationLocationRepository.kt`
- `app/src/main/java/org/openadsb/feeder/NativeBridge.kt`
- `app/src/main/java/org/openadsb/feeder/ReceiverService.kt`
- `app/src/main/cpp/CMakeLists.txt`
- `API.md`
- `BUILDING.md`
- `CONTRIBUTING.md`
- `CMakeLists.txt`
- `core/CMakeLists.txt`
- `core/README.md`
- `core/include/openadsb/station_location.hpp`
- `core/include/openadsb/modes.hpp`
- `core/include/openadsb/README.md`
- `core/src/station_location.cpp`
- `core/src/modes.cpp`
- `core/src/README.md`
- `app/src/main/cpp/native_bridge.cpp`
- `app/src/androidTest/java/org/openadsb/feeder/NativeBridgeTest.kt`
- `app/src/androidTest/java/org/openadsb/feeder/StationLocationRepositoryTest.kt`
- `docs/CORE_API.md`
- `docs/PLATFORM_SUPPORT.md`
- `ETAPA_1_0_REPORT.md`
- `INTEGRATIONS.md`
- `README.md`
- `ROADMAP.md`
- `SDR_SUPPORT.md`
- `SECURITY.md`
- `sdr/CMakeLists.txt`
- `sdr/include/openadsb/sdr/ISdrDevice.hpp`
- `STATION_CONFIGURATION.md`
- `tests/core/station_location_tests.cpp`
- `tests/core/README.md`
- `WEB_ADMINISTRATION.md`

No commit or push was made.

## Next steps

1. Run CMake configure/build/CTest on GitHub Linux and Windows runners and fix any actual failures.
2. Install/approve the local Windows build environment through the documented process, then verify Android Gradle and native builds.
3. Add GPS/map station source selection and migration/backup behavior for the Android station store; retain explicit user confirmation and manual coordinates.
4. Decide SDR dependency/license distribution terms before implementing one backend; then define and test descriptor and thread lifecycle on actual Android USB hardware.
5. Build and run the current DF17 tests, then implement/test DF18, velocity, global CPR, IQ demodulation and aircraft tracking before describing any aircraft data as live.
6. Add services, storage, output adapters and secured web administration only after those interfaces and dependency licenses are approved.
