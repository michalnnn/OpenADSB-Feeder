# Multiplatform build report

Current release candidate: v0.1.0-alpha.1, Windows 11 x64.

| Target | Status | Verified result / limitation |
|---|---|---|
| Windows C++17 core and rtl_tcp adapter | BUILD VERIFIED | Visual Studio Release CMake configure/build exit 0 |
| Windows CTest | TESTED | 3/3 tests passed, including real-IQ fixture replay and loopback rtl_tcp/session tests |
| Android NDK/JNI | BUILD VERIFIED | Gradle externalNativeBuildDebug completed for arm64-v8a, armeabi-v7a, x86 and x86_64 |
| Android debug APK | BUILD VERIFIED | assembleDebug exit 0; versionName=0.1.0-alpha.1; debug-signed APK |
| Android instrumentation | TESTED | 8/8 passed on Android 17 / API 37 AVD |
| Android JVM unit tests | NOT RUN | Gradle task reports NO-SOURCE |
| Android lint | TESTED | Task completed with 6 warnings and 0 errors |
| Qt desktop | NOT RUN | Qt 6 desktop target not built |
| Linux C++ | NOT RUN | No local Linux build in this Windows session |
| macOS C++ | NOT RUN | No local macOS build in this Windows session |
| Physical SDR / handset | NOT RUN | Only emulator and offline IQ fixture/capture tests were available |

The Android instrumentation and service checks used an emulator, not a physical phone. The external rtl_tcp endpoint had no server during runtime validation, so there was no live IQ feed. See ETAPA_2_4_BUILD_VERIFICATION.md for exact commands and outputs.
