# Etapa 2.2 – completion matrix

Status vocabulary: IMPLEMENTED, BUILD VERIFIED, TESTED, HARDWARE VERIFIED, PLANNED, BLOCKED, NOT RUN.

| Finding / requirement | Status | Files | Regression evidence | Result and remaining limit |
|---|---|---|---|---|
| A. Declare IPPROTO_TCP correctly on POSIX while keeping Winsock | IMPLEMENTED; BUILD VERIFIED | sdr/src/RtlTcpClient.cpp | Windows Release and Android NDK compile | PASS. POSIX includes netinet/in.h; Windows retains winsock2/ws2tcpip. Linux/macOS NOT RUN. |
| B. Define complete gain/AGC contract consistently in API and rtl_tcp adapter | IMPLEMENTED; TESTED | sdr/include/openadsb/sdr/ISdrDevice.hpp; sdr/include/openadsb/sdr/RtlTcpClient.hpp; sdr/src/RtlTcpClient.cpp; sdr/src/RtlTcpDevice.cpp; tests/core/rtl_tcp_client_tests.cpp; tests/core/station_location_tests.cpp | Four AGC/gain combinations, NaN and out-of-range rejection without emitted commands, exact valid manual-gain command sequence | PASS in Windows CTest. Device-supported gain steps cannot be acknowledged by rtl_tcp; no hardware gain confirmation. |
| C. Do not claim unmeasured IQ overrun state | IMPLEMENTED; TESTED | sdr/include/openadsb/sdr/ISdrDevice.hpp; sdr/src/RtlTcpDevice.cpp; tests/core/station_location_tests.cpp; tests/core/rtl_tcp_client_tests.cpp | Adapter returns Unknown; fake marks known states | PASS in Windows CTest. rtl_tcp has no reliable loss telemetry; actual loss is UNKNOWN. |
| D. Link the shared SDR adapter in Android JNI CMake | IMPLEMENTED; BUILD VERIFIED | app/src/main/cpp/CMakeLists.txt; sdr/CMakeLists.txt | Android NDK all-target and openadsb_native target; Ninja link command checked | PASS. Adapter and client archives appear in JNI link command. JNI/Kotlin has no runtime SDR calls; no USB added. |
| E. Declare Threads::Threads on the mutex-using adapter | IMPLEMENTED; BUILD VERIFIED | sdr/CMakeLists.txt; core/CMakeLists.txt | Windows Release and Android NDK configure/build | PASS. Android link command uses -pthread. Linux/macOS NOT RUN. |
| F. Correct architecture and SDR documentation | IMPLEMENTED | ARCHITECTURE.md; README.md; docs/CORE_API.md; SDR_SUPPORT.md; SDR_COMPATIBILITY_MATRIX.md; SDR_BACKEND_REPORT.md; MULTIPLATFORM_READINESS_REPORT.md; TEST_RESULTS.md | Source and build-result cross-check; diff check | PASS. Current docs distinguish external rtl_tcp transport, direct USB, JNI build wiring and hardware status. |
| Windows Release configure/build | BUILD VERIFIED | CMake targets under core and sdr | Exact configure/build commands in ETAPA_2_2_REPORT.md | PASS, exit 0. |
| Windows CTest | TESTED | openadsb_core_tests, openadsb_rtl_tcp_tests, openadsb_rtl_tcp_probe_fixture | CTest output | PASS, 3/3. |
| Known BSD fixture replay | TESTED | tests/core/fixtures/dump1090-modes1.bin through openadsb_rtl_tcp_probe | Direct probe and CTest | PASS: 356868 samples, 728 preambles, 207 candidates, 142 CRC-valid DF17, 142 decoded, one aircraft. |
| Android NDK native all-target build | BUILD VERIFIED | core, rtl_tcp client, device adapter, JNI shared library | CMake 3.22.1 + NDK 27.0.12077973, arm64-v8a | PASS, exit 0. |
| Android Gradle APK and tests | NOT RUN | Gradle project | No local Gradle 8.9 or wrapper; adb devices returned no attached devices | NOT RUN. No APK/device claim. |
| Linux/macOS/Qt builds | NOT RUN | — | No respective local environments/build run | NOT RUN. |
| Physical RTL-SDR/hardware operation | NOT RUN | — | No real rtl_tcp session or device used | NOT RUN; HARDWARE VERIFIED is not claimed. |
| MIT and BSD-3-Clause license verification | TESTED | LICENSE, LICENSES.md and fixture notice | scripts/check-licenses.sh | PASS, exit 0; license diff empty. |
| Whitespace verification | TESTED | Tracked diff and report files | git diff --check plus no trailing-whitespace scan of new reports | PASS, exit 0; Git printed only LF-to-CRLF notices. |

## Open items

- Android APK and Android device tests remain NOT RUN.
- Linux/macOS/Qt remain NOT RUN.
- Physical RTL-SDR and direct USB remain NOT RUN / PLANNED.
- rtl_tcp cannot confirm command application or reliably detect lost sample counts; those facts remain unknown.
- The JNI CMake target links the adapter, but the current Kotlin/JNI API does not expose receiver lifecycle or USB access.