# Android verification report — Etapa 1.4

## Status

- **Source/configuration reviewed:** Gradle root and app scripts, manifest, Kotlin activity/service/repository/bridge, native CMake and JNI functions, plus Android instrumentation test sources.
- **BUILD VERIFIED:** no.
- **TESTED:** no Android JVM, JNI, APK or instrumentation test ran in this environment.
- **HARDWARE VERIFIED:** no Android device, emulator, USB adapter or SDR backend is available.

## Configuration found

| Item | Project value | Local result |
|---|---|---|
| JDK / Java target | JDK 17; Java compile source and target 17 | `java` and `javac` not found |
| Android Gradle Plugin / Kotlin | AGP 8.7.3; Kotlin 2.0.21 | Gradle not available |
| Gradle | 8.9 expected by AGP 8.7.3 | no system Gradle and no `gradlew.bat` |
| Android SDK | Platform 35; Build Tools 34.0.0 | SDK root variables unset; default SDK path absent |
| Native toolchain | NDK 27.0.12077973; CMake 3.22.1; C++17 | Android SDK/NDK/CMake unavailable |
| ADB/device | Platform Tools/ADB | `adb` not found; no device/emulator check possible |

The selected Java and Kotlin JVM targets are both 17. `app/src/main/cpp/CMakeLists.txt` adds the shared `sdr` and `core` targets and builds `openadsb_native`; the manifest declares an optional USB-host feature and a service but no device filter or USB receiver implementation.

## Source review findings

- `MainActivity` uses `ComponentActivity` and Compose. The demo toggle changes only visible demo status; the UI explicitly shows no live receiver, USB adapter, or aircraft data.
- `ReceiverService` is a lifecycle-only `Service` with no foreground notification or capture loop. The manifest's foreground-service permission does not make this a working feeder.
- `NativeBridge` exposes a stateless station validation call and a link smoke test. JNI owns no `UsbDeviceConnection`, file descriptor, native device or worker thread, so there is no native resource leak path in these current methods.
- `StationLocationRepository` validates manual input, calls the shared native validator, and writes one user-confirmed station row in a SQLite transaction. Existing Android instrumentation source covers invalid/unconfirmed saves and reload of a saved station.
- No `UsbManager` permission flow, device attach/detach/reconnect handling, FD transfer, native cancellation, or receiver-data storage exists. Do not treat the service or optional manifest feature as USB support.

## Commands and results

| Command | Status / exit | Result |
|---|---|---|
| `Get-Command java,javac,gradle,adb` plus SDK environment/default-path inspection | TESTED / 0 | All four commands and SDK root were unavailable. |
| `gradle --no-daemon assembleDebug :app:externalNativeBuildDebug` | NOT RUN | Gradle/JDK/SDK are absent. No APK or JNI library was created or inspected. |
| `gradle connectedDebugAndroidTest` | NOT RUN | No Gradle/SDK and no connected device or emulator. |
| Native CMake build | NOT RUN | NDK, CMake and host toolchain unavailable. |

The Android source tests are **IMPLEMENTED**, not passing test evidence. No emulator was installed and no SDK license was accepted.

## Next steps

Follow the exact manual Windows Android setup in [WINDOWS_BUILD.md](WINDOWS_BUILD.md), then run the commands listed there and in `BUILDING.md`. Review each SDK package license manually before accepting it. APK contents and JNI ABI/package inclusion remain unverified until a real successful build is available.
