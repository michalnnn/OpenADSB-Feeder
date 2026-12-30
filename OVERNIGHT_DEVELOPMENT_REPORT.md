# Overnight development report

## Baseline and scope

- Branch: `develop`; HEAD at task start: `f006328` (`Fix Compose MainActivity base class`).
- The prior Etapa 1.0 workspace changes were preserved. No destructive Git operation, package installation, license acceptance, commit, push or GitHub setting change was performed.
- The local environment has no CMake, CTest, C++ compiler, JDK, Gradle, Android SDK variables or ADB. This prevents local build/test verification.

## Work completed

| Area | Status | Result |
|---|---|---|
| Portable C++ station domain | IMPLEMENTED | Coordinate validation, optional altitude/accuracy metadata, great-circle distance and initial bearing |
| Mode S / ADS-B | IMPLEMENTED | CRC-checked DF17 extraction for TC 1–4 callsigns and TC 9–18 Q-bit altitude/raw airborne CPR fields; other DF17/DF18 payloads remain unsupported |
| Airborne CPR | IMPLEMENTED | Global even/odd CPR decode with parity/range/10-second checks and a known reference vector |
| Aircraft tracker | IMPLEMENTED | Single-owner tracker with bounded aircraft count/history, stale expiry, out-of-order rejection and deterministic snapshots |
| IQ / DF17 pipeline | IMPLEMENTED | Unsigned 8-bit IQ conversion, streaming preamble detection and PPM slicing at exactly 2 MS/s, explicit CRC validation, sample gap reset and handoff to the tracker |
| SDR API | IMPLEMENTED | Platform-neutral abstract backend/device types; no concrete driver/backend |
| Android station | IMPLEMENTED | Manual station entry, explicit antenna-location confirmation, local SQLite row and JNI core validation |
| Android UI | IMPLEMENTED | Dark demo dashboard, navigation, unavailable states and manual station setup; no live telemetry |
| C++ tests | IMPLEMENTED | Station, known DF17, global CPR, tracker and synthetic IQ/pipeline assertions; no local execution |
| Qt desktop | IMPLEMENTED | Optional Qt 6 shell linked to the shared core with Dashboard, Aircraft, detail, coordinate plot, SDR, Station and Diagnostics views; raw unsigned 8-bit IQ file replay is processed in small UI timer blocks; target not built |
| Android instrumentation tests | IMPLEMENTED | JNI validation and station persistence source tests |
| Cross-platform C++ CI configuration | IMPLEMENTED | CMake/CTest matrix configured for Ubuntu, Windows and macOS; workflow not run |
| Feeder integration research | IMPLEMENTED | FR24 official manual and ADS-B Exchange official feeder hub reviewed; no adapter or undocumented protocol used |
| Remaining receiver and web product | PLANNED | No live SDR backend, frequency/timing recovery, complete Mode S coverage, service/API/web server/authentication or network output |

## Verification

| Command/check | Status | Result |
|---|---|---|
| `git diff --check` | TESTED | No whitespace errors; Git emitted only LF-to-CRLF conversion notices |
| Changed/new file trailing-whitespace scan | TESTED | No trailing whitespace found |
| Secret/private-key/token and local absolute-path scan | TESTED | No matches in repository files |
| Build-artifact scan (`.apk`, `.aab`, native binaries, keystores) | TESTED | No matching artifacts found |
| `cmake -S . -B build/core -DBUILD_TESTING=ON` | NOT RUN | CMake unavailable |
| `cmake --build build/core --config Release --parallel` | NOT RUN | No CMake or C++ compiler |
| `ctest --test-dir build/core --build-config Release --output-on-failure` | NOT RUN | CTest unavailable; test executable was not built |
| Qt desktop configure/build | NOT RUN | CMake, Qt 6 CMake package and a C++ compiler are unavailable |
| `gradle --no-daemon assembleDebug :app:externalNativeBuildDebug` | NOT RUN | Java, Gradle and local Android SDK unavailable |
| `gradle connectedDebugAndroidTest` | NOT RUN | Android toolchain/device/emulator unavailable |
| Windows/Linux GitHub Actions CMake jobs | NOT RUN | Configuration exists; no push/PR was made to trigger it |
| SDR hardware tests | NOT RUN | No concrete backend or connected SDR exists |

The DF17 known test vectors were checked with an equivalent small Node calculation while developing the tests. This is not a C++ build or test result and does not upgrade the source to BUILD VERIFIED or TESTED. `git diff --check` remains clean after the continued implementation work; Git emitted only LF-to-CRLF notices.

## License and external integrations

No dependency was added and the MIT `LICENSE` is unchanged. No new terms were accepted. The FR24 manual documents `beast-tcp` and `avr-tcp` and describes a Linux feeder, not Android. ADS-B Exchange advertises its own Android and Windows beta feeder clients but no integration for OpenADSB has been implemented. Project outputs remain unimplemented.

## Remaining blockers and next steps

1. Install/approve the Windows build toolchain through the documented process, then run CMake, Gradle and Android instrumentation checks.
2. Observe the configured Linux and Windows CI jobs after a maintainer opens a PR or otherwise triggers a run.
3. Compile and run the current C++ tests, fix issues found, then add surface CPR, velocity and broader Mode S/ADS-B field support.
4. Resolve SDR driver licensing before selecting/implementing a backend; then test USB permission, FD lifetime, detach and restart on physical hardware.
5. Add GPS/map station source selection, desktop persistence and Android service integration.
6. Implement web/API/authentication and output services only after technology/license reviews and testable service boundaries are defined.

See [ETAPA_1_0_REPORT.md](ETAPA_1_0_REPORT.md), [TEST_RESULTS.md](TEST_RESULTS.md), [MULTIPLATFORM_READINESS_REPORT.md](MULTIPLATFORM_READINESS_REPORT.md), [SDR_COMPATIBILITY_MATRIX.md](SDR_COMPATIBILITY_MATRIX.md) and [GITHUB_READINESS_CHECKLIST.md](GITHUB_READINESS_CHECKLIST.md).
