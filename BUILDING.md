# Building OpenADSB Feeder

## Portable C++ core

Requirements: CMake 3.22.1 or newer and a C++17 compiler (MSVC 2022, GCC or Clang). The core and tests have no external C++ library dependencies. The optional desktop target requires Qt 6.2 or newer.

```sh
cmake -S . -B build/core -DBUILD_TESTING=ON
cmake --build build/core --config Release
ctest --test-dir build/core --build-config Release --output-on-failure
```

The tests cover station coordinate validation/geodesics, DF17 CRC and fields, global airborne and reference-based surface CPR, TC19 velocity, aircraft tracking, unsigned IQ conversion, synthetic 2 MS/s DF17 demodulation and a real public IQ fixture replay through `ReceiverPipeline`. Source test coverage does not imply that tests have run. They do not test timing/frequency recovery, complete ADS-B decoding, a database or SDR hardware.

## Android

The Android project uses JDK 17, Android Gradle Plugin 8.7.3, Kotlin 2.0.21, Gradle 8.9, Android SDK Platform 35, Build Tools 34.0.0, NDK 27.0.12077973 and CMake 3.22.1. GitHub Actions provisions Gradle 8.9. The repository currently has no Gradle Wrapper, so a locally installed Gradle 8.9 is needed before running:

```sh
gradle --no-daemon assembleDebug :app:externalNativeBuildDebug
```

The Android CMake target adds the same `core` CMake target used by the standalone CMake build and links `openadsb_native` against it. CI builds the debug APK/JNI target, runs `testDebugUnitTest` and `lintDebug`, and compiles `assembleDebugAndroidTest`. Instrumentation execution requires a suitable device or emulator and is not included in the current hosted workflow. On this Windows machine, the Android build was **NOT RUN** because JDK 17, Gradle, Android SDK/NDK and ADB are absent. The shared C++ core itself was built and tested on Windows; that does not verify Android ABI packaging or JNI execution. See [ETAPA_1_6_REPORT.md](ETAPA_1_6_REPORT.md) for the exact inventory and results.

## Desktop

The Qt 6 Widgets desktop shell is optional and is not required by the core or Android build. Install Qt 6.2 or newer with its CMake package, then configure it with:

```sh
cmake -S . -B build/desktop -DBUILD_TESTING=ON -DOPENADSB_BUILD_QT_DESKTOP=ON
cmake --build build/desktop --config Release
```

The shell links `openadsb_core` and can replay raw interleaved unsigned 8-bit I/Q capture files at 2 MS/s. It does not configure or receive from SDR hardware, and no map tiles or durable station storage are included. This target has not been compiled in the current environment. Installers, concrete SDR backends and platform packages remain unimplemented.
