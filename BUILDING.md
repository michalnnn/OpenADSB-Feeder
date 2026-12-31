# Building OpenADSB Feeder

## Portable C++ core

Requirements: CMake 3.22.1 or newer and a C++17 compiler (MSVC, GCC or Clang). The core and tests have no external C++ library dependencies. The optional desktop target requires Qt 6.2 or newer.

    cmake -S . -B build/core -DBUILD_TESTING=ON
    cmake --build build/core --config Release
    ctest --test-dir build/core --build-config Release --output-on-failure

The Windows Release build and all three CTest cases passed for v0.1.0-alpha.1. The public raw-IQ fixture replay produced 142 CRC-valid DF17 frames and one tracked aircraft. Test-source coverage does not imply complete ADS-B support or hardware reception.

## Android

The Android project uses JDK 17, Android Gradle Plugin 8.7.3, Kotlin 2.0.21, Gradle 8.9, Android SDK Platform 35, Build Tools 34.0.0, NDK 27.0.12077973 and Android CMake 3.22.1. The repository has no Gradle Wrapper, so a locally installed Gradle 8.9 is needed. Install Android SDK components and accept their terms through official tooling as appropriate; this project's workflow does not accept Android SDK licenses automatically.

    gradle --no-daemon :app:externalNativeBuildDebug :app:assembleDebug
    gradle --no-daemon :app:testDebugUnitTest :app:connectedDebugAndroidTest :app:lintDebug

The first command builds the JNI/native targets and debug APK. connectedDebugAndroidTest needs an attached device or emulator. For v0.1.0-alpha.1, the native/APK build passed and 8/8 instrumentation tests passed on an Android 17 emulator. testDebugUnitTest currently reports NO-SOURCE; lint completes with six warnings and no errors.

The Android CMake project includes the same core target used by standalone CMake and links openadsb_native to openadsb_core and openadsb_rtl_tcp_device. This verifies a shared source target, not live RTL-SDR operation.

## Desktop

The optional Qt 6 Widgets shell is not required by the core or Android build. With Qt 6.2 or newer installed:

    cmake -S . -B build/desktop -DBUILD_TESTING=ON -DOPENADSB_BUILD_QT_DESKTOP=ON
    cmake --build build/desktop --config Release

The shell can replay raw interleaved unsigned 8-bit I/Q files at 2 MS/s. It is not connected to a live SDR receiver and has not been built in this release. Linux/macOS and Qt builds remain NOT RUN.
