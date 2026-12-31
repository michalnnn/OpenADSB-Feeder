# OpenADSB Feeder

**OpenADSB Feeder** is an MIT-licensed, multiplatform ADS-B receiver project. This first public release is an early alpha: the shared C++17 core and Android application are under active development, and live RTL-SDR reception has not been hardware-verified in this release.

## What works in this alpha

- A shared C++17 receiver core with partial DF17 decoding, CRC validation, callsign and selected altitude/velocity fields, airborne CPR and reference-based surface CPR, plus aircraft tracking.
- A streaming unsigned 8-bit interleaved I/Q path and an external `rtl_tcp` adapter. The project does not bundle an SDR driver or `rtl_tcp` executable.
- Android Kotlin/Compose UI backed by the shared core through JNI. It includes a foreground receiver service, receiver state/error/counters, a decoded-aircraft list/detail data path, station settings and an explicitly separate demo panel.
- Aircraft rows are derived from the receiver tracker. The map screen shows only valid decoded positions and clearly reports that no map provider or basemap is configured.
- Windows Release C++ build and CTest pass. The public raw-IQ fixture replay produces 142 CRC-valid DF17 messages and one tracked aircraft. Android native targets build for arm64-v8a, armeabi-v7a, x86 and x86_64; Android instrumentation passed on an Android 17 emulator.

These results validate software paths and a fixture. They do **not** establish live aircraft reception from an RTL-SDR. The available local radio capture replayed with zero CRC-valid DF17 frames.

## Download and install Android APK

Download **`OpenADSB-Feeder-0.1.0-alpha.1-android.apk`** from the [GitHub Releases page](https://github.com/michalnnn/OpenADSB-Feeder/releases). On an Android device running Android 8.0 (API 26) or newer:

1. Open the downloaded APK and review Android's install prompt.
2. If Android asks, allow the browser or file manager to install this APK, then return to the installer.
3. Launch OpenADSB Feeder. The app requests notification permission when starting its foreground receiver service.

This alpha artifact is built from the Android **debug** variant and uses debug signing. It is for evaluation, not Play Store or production distribution. Verify the SHA-256 published with the release asset before installing it.

## SDR connection

The Android receiver connects to a separately running `rtl_tcp` service over TCP. Its initial endpoint is `127.0.0.1:1234`; on a phone, loopback means the phone itself. Configure the host and port to a reachable, trusted server that you installed and started separately. The app does not include that executable.

The RTL-SDR Blog V4/V4L Lite has not been tested with this Android alpha. Direct Android USB/USB Host SDR reception is **not implemented**. `rtl_tcp` is plain TCP without built-in authentication or encryption; do not expose it to untrusted or public networks. The separately obtained server has its own license; this repository does not make a legal conclusion about combined distribution.

The Windows C++ `rtl_tcp` adapter builds and is covered by loopback tests, but no Qt desktop UI is connected to it. Linux/macOS Qt targets and web administration are not release-ready.

## Known limitations

- Partial Mode S/DF17 coverage only. DF18 and complete Mode S decoding, robust timing/frequency recovery and broader message coverage are not implemented.
- No physical RTL-SDR or physical Android device verification for this release. The emulator test had no running `rtl_tcp` endpoint, so it correctly remained in reconnecting state with zero IQ counters and no LIVE status.
- The map has no tile provider or basemap.
- `testDebugUnitTest` currently has no JVM test sources. Android instrumentation tests cover the JNI and UI data parsing paths.
- Android lint completes with six warnings: five dependency-age recommendations and one missing application icon. No dependency was upgraded solely to silence warnings, and no branding artwork was available to add.
- The project has no Gradle Wrapper. Build with the documented Gradle version and installed Android SDK components below.

## Build and test

Required Android tools: JDK 17, Gradle 8.9, Android SDK Platform 35, Build Tools 34.0.0, NDK 27.0.12077973 and Android CMake 3.22.1. Install and accept SDK terms through the official Android tooling as appropriate for your environment; the project workflow does not accept SDK licenses automatically.

Android debug APK and native targets:

```powershell
gradle --no-daemon :app:externalNativeBuildDebug :app:assembleDebug
gradle --no-daemon :app:testDebugUnitTest :app:connectedDebugAndroidTest :app:lintDebug
```

`connectedDebugAndroidTest` requires an attached device or running emulator. The Android Gradle build compiles the JNI library for the configured ABIs.

Windows C++ core and tests:

```powershell
cmake -S . -B build/core -DBUILD_TESTING=ON
cmake --build build/core --config Release
ctest --test-dir build/core -C Release --output-on-failure
```

See [release notes](RELEASE_NOTES.md), [changelog](CHANGELOG.md), [BUILDING.md](BUILDING.md), [architecture](ARCHITECTURE.md), [SDR support](SDR_SUPPORT.md), [test results](TEST_RESULTS.md), [license inventory](LICENSES.md), [contribution guide](CONTRIBUTING.md) and [security policy](SECURITY.md). Stage-specific implementation and limitations are recorded in the [Etapa 2.4 report](ETAPA_2_4_REPORT.md).

## License

Project-authored code and documentation use the [MIT License](LICENSE). The public IQ fixture retains its BSD-3-Clause notice in [tests/core/fixtures/NOTICE.md](tests/core/fixtures/NOTICE.md); other third-party terms are listed in [LICENSES.md](LICENSES.md).
