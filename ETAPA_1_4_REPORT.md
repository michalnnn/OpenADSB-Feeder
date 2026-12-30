# OpenADSB Feeder — Etapa 1.4 report

**Date:** 2026-12-30 UTC
**Branch / HEAD:** `develop` / `f006328`
**Overall result:** **BLOCKED** for build and runtime verification. Source review, Windows inventory, static checks and safe corrections were completed. No build or project test passed because none could be run.

## What is actually implemented

- The portable C++ source contains selected DF17 CRC/field decoding, airborne and reference-based surface CPR, selected Q-bit altitude, TC19 velocity subtypes and a bounded in-memory tracker.
- The C++ test source contains independent published message/position/velocity vectors, synthetic IQ block tests, tracker checks, and an OpenADSB `ReceiverPipeline` replay of the BSD-3-Clause `modes1.bin` fixture.
- Android source contains a Compose demo with explicit unavailable/live-data labels, station persistence/validation in SQLite, and stateless JNI station validation. The service is only a lifecycle placeholder; USB capture and actual feeder operation are not implemented.
- Qt desktop source contains a shell connected to the shared C++ pipeline and raw-file replay. It has not been compiled or launched.
- The GitHub workflow defines the C++ Ubuntu/Windows/macOS matrix, CTest JUnit artifact, Android SDK component installation and APK artifact steps. It has not been run.

“Implemented” in this report describes source/configuration only. No statement above means the code compiled or passed a test.

## Corrections made in this stage

| Severity | Finding and correction | Regression evidence | Execution status |
|---|---|---|---|
| MEDIUM | The tracker accepted a TC19 GNSS/barometric altitude difference of 3,150 ft, above the finite encoding ceiling of 3,125 ft. The range check now uses 3,125 ft. | Added assertion that 3,150 ft is rejected. | IMPLEMENTED; C++ build and test NOT RUN. |
| MEDIUM | Southern surface CPR selected a southern latitude but calculated the longitude index with NL values from the northern aliases. The longitude-zone check and index are now recalculated for each hemisphere candidate. | Added an encoded southern pair around `-37.5°, 20°`, where southern and northern alias NL counts differ. | IMPLEMENTED; C++ build and test NOT RUN. |
| LOW | A newly added overrange velocity assertion dereferenced an optional without checking the independent test vector had decoded. The assertion is now guarded. | Optional is checked before dereference and mutation. | IMPLEMENTED; C++ build and test NOT RUN. |
| LOW | The demodulator tail-discard calculation could retain samples from a frame already consumed, risking replay on a later contiguous block. It now discards the scanned/consumed prefix and retains only an untestable tail. | Added a third contiguous-frame regression after a two-frame block; expects one new output and three cumulative CRC-valid frames. | IMPLEMENTED; C++ build and test NOT RUN. |
| LOW | The Windows CTest helper could rely only on `CTestTestfile.cmake`; CTest may return success for an empty registered suite. It now enumerates `ctest --show-only=json-v1` and fails when the list is empty. | PowerShell parser passed; this new branch was not reached because CTest is unavailable. | IMPLEMENTED; branch runtime NOT RUN. |

The protocol corrections were checked against [The 1090 MHz Riddle — airborne velocity](https://mode-s.org/1090mhz/content/ads-b/5-airborne-velocity.html), [surface position](https://mode-s.org/1090mhz/content/ads-b/4-surface-position.html) and its Q-bit altitude rule in [airborne position](https://mode-s.org/1090mhz/content/ads-b/3-airborne-position.html). The southern hemisphere issue was also checked against the independently published [pyModeS surface decoder source](https://mode-s.org/pymodes/api/_modules/pyModeS/decoder/bds/bds06.html). The source assertions do not establish that the C++ changes compile.

## Windows environment and real commands

The host returned Windows `10.0.26300.10253`, AMD64, PowerShell `7.7.0`, and 366.51 GB free on C: at the check. Visual Studio Community `18.13.12514.329` exists, but `vswhere` found no MSVC x64/x86, Windows SDK or VS CMake component. CMake, CTest, Ninja, Qt tools, JDK 17, Gradle and ADB are unavailable. Android SDK environment variables are unset and the default SDK directory is absent. `gradlew.bat` is absent. `winget.exe` resolves to the WindowsApps alias, but the process failed to launch with Windows “The system cannot access the file”; no installation was attempted.

The five PowerShell scripts were parsed and then invoked under PowerShell 7 without changing execution policy:

| Command | Exit | Actual result |
|---|---:|---|
| `pwsh -NoLogo -NoProfile -File scripts/windows/check-toolchain.ps1` | 1 | Correct missing-tool diagnostics for MSVC, Windows SDK, CMake and CTest. |
| `pwsh -NoLogo -NoProfile -File scripts/windows/configure-core.ps1` | 1 | CMake-missing guard. |
| `pwsh -NoLogo -NoProfile -File scripts/windows/build-core.ps1` | 1 | Build directory not configured. |
| `pwsh -NoLogo -NoProfile -File scripts/windows/test-core.ps1` | 1 | CTest configuration missing. The added zero-test guard was not reached. |
| `pwsh -NoLogo -NoProfile -File scripts/windows/build-qt.ps1` | 1 | Qt configuration missing. |
| PowerShell parser over `scripts/windows/*.ps1` | 0 | All five scripts had no syntax errors. |
| `git diff --check` | 0 | No whitespace errors; line-ending notices only. |

No CMake configure, compiler invocation, CTest, Qt build, Android build, APK/JNI inspection, instrumentation test or hosted workflow ran. The full command-by-command details and manual setup path are in [BUILD_VERIFICATION_REPORT.md](BUILD_VERIFICATION_REPORT.md) and [WINDOWS_BUILD.md](WINDOWS_BUILD.md).

## Decoder and real fixture status

The source assertions include the published KLM1023 callsign, an airborne CPR pair, a surface CPR pair with reference-resolved coordinates, and TC19 worked vectors. Their independent expected values remain source-only in this environment. No claim is made that CPR, TC19 or CRC passed runtime tests.

The fixture file length and SHA-256 were actually checked, but the project did not replay it. **Accepted blocks, processed samples, preambles, candidate frames, CRC-valid DF17 frames, decoded messages, unique ICAO addresses and tracked aircraft are all unknown.** Do not interpret unknown as zero. See [DECODER_VERIFICATION_REPORT.md](DECODER_VERIFICATION_REPORT.md) and [IQ_REPLAY_VERIFICATION_REPORT.md](IQ_REPLAY_VERIFICATION_REPORT.md).

## Android, Qt, CI and licensing

- Android uses JDK 17 / AGP 8.7.3 / Gradle 8.9 / Platform 35 / Build Tools 34.0.0 / NDK 27.0.12077973 / CMake 3.22.1 in source configuration. All local builds and tests are NOT RUN. There is no Android device or emulator evidence.
- Qt 6.2+ is optional; no Qt license was accepted and no Qt build was attempted.
- The workflow is read-only for contents and statically requests exact Android SDK packages. Its own code does not accept or suppress Android SDK license prompts. Public GitHub runner image documentation shows command-line tools and says its image build pre-accepts SDK terms outside this workflow. Hosted installation still depends on those preaccepted license files and Google repository access; no live runner job was run. See [CI_VERIFICATION_REPORT.md](CI_VERIFICATION_REPORT.md).
- The project MIT `LICENSE` is unchanged. The fixture retains its separate BSD-3-Clause notice. No runtime library was added. A limited known-token/private-key pattern scan found no matches and common build/keystore extensions were absent; this does not replace a comprehensive secret scanner or SBOM. See [SECURITY_LICENSE_AUDIT.md](SECURITY_LICENSE_AUDIT.md).

## Required reports and matrix

- [ETAPA_1_4_EXECUTION_CHECKLIST.md](ETAPA_1_4_EXECUTION_CHECKLIST.md) records Etapa 1.4 tasks and exact guard outcomes.
- [ETAPA_1_4_COMPLETION_MATRIX.md](ETAPA_1_4_COMPLETION_MATRIX.md) maps all 118 Etapa 1.3 IDs and marks test execution separately from source state.
- [BUILD_VERIFICATION_REPORT.md](BUILD_VERIFICATION_REPORT.md)
- [DECODER_VERIFICATION_REPORT.md](DECODER_VERIFICATION_REPORT.md)
- [IQ_REPLAY_VERIFICATION_REPORT.md](IQ_REPLAY_VERIFICATION_REPORT.md)
- [ANDROID_VERIFICATION_REPORT.md](ANDROID_VERIFICATION_REPORT.md)
- [CI_VERIFICATION_REPORT.md](CI_VERIFICATION_REPORT.md)
- [SECURITY_LICENSE_AUDIT.md](SECURITY_LICENSE_AUDIT.md)

## What blocks the next verification pass

1. Manually add the Visual Studio **Desktop development with C++** workload, MSVC x64/x86 tools, Windows SDK and CMake/CTest through the normal installer UI. Then run the five Windows scripts.
2. Manually install Temurin JDK 17, Android Studio/SDK Platform 35, Build Tools 34.0.0, NDK 27.0.12077973, CMake 3.22.1 and Gradle 8.9. Review any Android SDK license prompt yourself before accepting. No wrapper can be generated with the current absent Gradle installation.
3. Run core CMake/build/CTest and capture the actual fixture counters. Then run Android Gradle/JNI and connected instrumentation tests if a suitable device or emulator is present.
4. Review Qt terms before installing Qt, and provide supported hardware plus a separately approved SDR dependency/backend decision before claiming live reception.
5. After a permitted workflow publication, inspect hosted CI logs and downloaded artifacts. No push or commit was made in this stage.

## Final status

- **IMPLEMENTED:** source/configuration reviewed and safe fixes/regressions added.
- **TESTED:** Windows inventory/guards, PowerShell parsing, fixture identity, limited security scans and whitespace check.
- **BUILD VERIFIED:** no.
- **HARDWARE VERIFIED:** no.
- **NOT RUN:** C++ build/CTest/fixture replay, Android build/tests, Qt build and hosted CI.
- **Git:** branch and history unchanged; no commit, push or merge.
