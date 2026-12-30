# Etapa 1.3 — Execution report

## Stav

**IMPLEMENTED** — added source and CI preparation described below. **BUILD VERIFIED: no. TESTED: only static and PowerShell checks listed below. HARDWARE VERIFIED: no.** CMake, CTest, MSVC, Android SDK/JDK/Gradle and Qt are unavailable locally. No CI run was started because the workflow changes remain local and the user prohibited publishing them.

## Implemented during this work

- Added surface movement/track extraction for DF17 type codes 5–8, reference-based global surface CPR, aircraft state fields and late/corrected surface-reference recomputation.
- Added TC19 airborne velocity subtype 1–4 decoding and tracking for ground components, ground speed/course, IAS/TAS, magnetic heading, vertical rate/source, GNSS-minus-baro difference and NACv bits.
- Expanded C++ source assertions with published surface and velocity vectors, CPR age boundaries, late/corrected station reference, every split point through a synthetic DF17 frame, two frames in one IQ block, uniform background and an SDR contract test double.
- Added fixture replay counters for accepted blocks, processed IQ samples, detected preambles, sliced frame candidates, CRC-valid DF17 frames, decoded messages, unique decoded ICAO addresses and tracked aircraft. Values are printed by the project CTest executable, but remain unknown until it runs.
- Added a no-dependency license notice/hash script, a CI notice/whitespace job, a three-OS C++ CMake/CTest matrix, JUnit output upload and the existing Android APK upload.
- Prepared `WINDOWS_BUILD.md` and five safe PowerShell scripts for inventory, configure, core build, CTest and optional Qt build. Missing-tool guard paths were run and returned explicit blocked diagnostics without creating build directories.
- Audited the Android station repository and JNI call path. The current native calls hold no persistent descriptor or buffer. Android remains a demo with no USB acquisition.
- Preserved the MIT project license. The `modes1.bin` BSD-3-Clause license and notice remain next to the fixture.

## Files changed or added in Etapa 1.3

- Decoder, CPR, tracker and IQ code/tests: `core/src/modes.cpp`, `core/include/openadsb/modes.hpp`, `core/src/cpr.cpp`, `core/include/openadsb/cpr.hpp`, `core/src/aircraft_tracker.cpp`, `core/include/openadsb/aircraft_tracker.hpp`, `core/src/iq_demodulator.cpp`, `core/include/openadsb/iq_demodulator.hpp`, `core/src/receiver_pipeline.cpp`, `core/include/openadsb/receiver_pipeline.hpp`, `tests/core/station_location_tests.cpp`.
- CI and license checks: `.github/workflows/android.yml`, `scripts/check-licenses.sh`, `LICENSES.md`.
- Windows tooling: `WINDOWS_BUILD.md`, `scripts/windows/check-toolchain.ps1`, `configure-core.ps1`, `build-core.ps1`, `test-core.ps1`, `build-qt.ps1`.
- Current-state docs: `ARCHITECTURE.md`, `README.md`, `ROADMAP.md`, `BUILDING.md`, `docs/CORE_API.md`, `docs/PLATFORM_SUPPORT.md`, `core/README.md`, `core/include/openadsb/README.md`, `core/src/README.md`, `tests/core/README.md`, `SDR_SUPPORT.md`, `TEST_RESULTS.md`, `ETAPA_1_3_EXECUTION_CHECKLIST.md`.
- Required reports: this file, `MULTIPLATFORM_BUILD_REPORT.md`, `WINDOWS_TOOLCHAIN_REPORT.md`, `ADS_B_DECODER_REPORT.md`, `IQ_PIPELINE_REPORT.md`, `SDR_BACKEND_REPORT.md`, and `ETAPA_1_3_COMPLETION_MATRIX.md`.

The working tree also contains work from earlier stages. No pre-existing implementation was deleted. No commit, push, reset or install was performed.

## Checks actually performed

| Check | Result |
|---|---|
| Windows host inventory and Visual Studio component checks | TESTED; MSVC, Windows SDK, CMake and CTest absent |
| `scripts/windows/check-toolchain.ps1` | TESTED; exited 1 and listed missing components |
| Windows configure/build/test/Qt guard scripts | TESTED; exited 1 with missing-tool or unconfigured-build diagnostics; no build directories were created |
| PowerShell parser over five `scripts/windows/*.ps1` files | TESTED; all parsed without syntax errors |
| `git diff --check` | TESTED; exit 0; Git printed only LF-to-CRLF conversion notices |
| Fixture SHA-256 and license files | TESTED by PowerShell inspection; SHA-256 matches `3A33E16025DA8669149C780075950B4E908CA036EA21F9583C113F60D5FB3094` |
| Limited known-key/token and binary/keystore file scans | TESTED; no matches |
| `bash scripts/check-licenses.sh` | BLOCKED before script startup; Git Bash failed MSYS initialization with `NtCreateDirectoryObject ... 0xC0000022` |
| CMake configure, C++ compile, CTest including `modes1.bin` | NOT RUN; CMake/MSVC/CTest unavailable |
| Android build/instrumentation, Qt build, Linux/macOS build | NOT RUN |
| SDR hardware reception | NOT RUN; no backend or connected SDR |

## Reference vectors

Surface CPR and TC19 expected values in source are based on the published worked examples in [The 1090 MHz Riddle — surface position](https://mode-s.org/1090mhz/content/ads-b/4-surface-position.html) and [The 1090 MHz Riddle — airborne velocity](https://mode-s.org/1090mhz/content/ads-b/5-airborne-velocity.html). Assertions are independent source expectations, not executed results.

## Remaining blockers

- Install MSVC C++ tools, a Windows SDK, CMake 3.22.1+ and CTest using the normal Visual Studio Installer flow; no installation was attempted.
- Provide JDK 17, Android Studio/SDK, Gradle 8.9, the pinned Android NDK/CMake and a suitable test device/emulator for Android validation.
- Run the uncommitted workflow in GitHub Actions through the normal review process to get Ubuntu, Windows and macOS results.
- Resolve Qt module licensing and install a reviewed Qt 6 development package before a Qt build.
- Do not add a production RTL-SDR backend until its license/distribution path and Android USB FD behavior are reviewed and hardware-tested.
- Continue unsupported Mode S/DF18, emergency/squawk, quality metadata and output/service work.

