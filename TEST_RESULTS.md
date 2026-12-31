# Test results — v0.1.0-alpha.1

This is the current release-candidate snapshot. Historical stage-specific reports retain their original dated environment results; those older snapshots are not the current tool inventory.

## Current results (Windows 11 x64, 2026-12-31)

| Check | Status | Command / task | Result |
|---|---|---|---|
| Windows Release CMake configure | BUILD VERIFIED | Visual Studio CMake 4.3.1: configure build-windows-etapa-1-9 with CMAKE_BUILD_TYPE=Release | Exit 0 |
| Windows Release C++ build | BUILD VERIFIED | Visual Studio CMake --build build-windows-etapa-1-9 --config Release --parallel 8 | Exit 0 |
| Windows CTest | TESTED | Visual Studio CTest --test-dir build-windows-etapa-1-9 -C Release --output-on-failure | Exit 0; 3/3 passed |
| Public real-IQ fixture replay | TESTED | openadsb_rtl_tcp_probe.exe --replay-u8iq tests/core/fixtures/dump1090-modes1.bin | 356,868 samples; 728 preambles; 207 candidates; 142 CRC-valid DF17; 142 decoded; 1 tracked aircraft |
| Local IQ capture replay | TESTED | openadsb_rtl_tcp_probe.exe --replay-u8iq captures/live-rtl-sdr-20261230-01/samples.u8iq | 9,965,568 samples; 145,591 preambles; 79,635 candidates; 0 CRC-valid DF17/messages/aircraft |
| Android native/NDK build | BUILD VERIFIED | Gradle 8.9 task :app:externalNativeBuildDebug | Exit 0 for arm64-v8a, armeabi-v7a, x86 and x86_64 |
| Android debug APK | BUILD VERIFIED | Gradle 8.9 task :app:assembleDebug | Exit 0; versionCode 1, versionName 0.1.0-alpha.1; debug signed |
| Android instrumentation | TESTED | Gradle 8.9 task :app:connectedDebugAndroidTest | 8/8 passed on Android 17 / API 37 AVD |
| Android JVM unit tests | NOT RUN | Gradle 8.9 task :app:testDebugUnitTest | NO-SOURCE; no JVM test cases exist |
| Android lint | TESTED | Gradle 8.9 task :app:lintDebug | Exit 0; 6 warnings, 0 errors |
| Project and fixture license check | TESTED | Git for Windows Bash scripts/check-licenses.sh | Exit 0; MIT and BSD-3-Clause notices verified |
| Tracked-change whitespace check | TESTED | git diff --check | Exit 0; Git printed only LF-to-CRLF conversion advisories |
| Physical Android / RTL-SDR | NOT RUN | N/A | No physical handset or SDR test in this release |

The Android build tasks above were invoked together with:

    & 'C:\Gradle\gradle-8.9\bin\gradle.bat' --no-daemon --console=plain :app:externalNativeBuildDebug :app:assembleDebug :app:testDebugUnitTest :app:connectedDebugAndroidTest :app:lintDebug

The Windows CMake configure/build/CTest tasks used Visual Studio 18 Community's CMake and CTest 4.3.1 executables from the installed Visual Studio CMake component. CMake was not on the PowerShell PATH.

Android emulator runtime showed the notification permission prompt and foreground connectedDevice service. With no server at 127.0.0.1:1234, it showed reconnect/error and zero IQ counters; it did not show LIVE. The aircraft screen was empty and map screen stated that no provider was configured. This is emulator/UI lifecycle evidence, not hardware evidence.

## Toolchain used

Temurin JDK 17.0.21.1; Gradle 8.9; Android Gradle Plugin 8.7.3; Kotlin 2.0.21; Android SDK Platform 35; Build Tools 34.0.0; NDK 27.0.12077973; Android CMake 3.22.1. The Android Gradle Wrapper is absent, so the installed Gradle 8.9 executable was used. Linux/macOS and Qt builds were not run.

## Earlier stage reports

Dated reports under ETAPA_0_*, ETAPA_1_* and ETAPA_2_* record the state at each stage. Their historical NOT RUN results are not updated retroactively; use this snapshot and ETAPA_2_4_REPORT.md for the current alpha.
