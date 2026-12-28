# ETAPA 0.1 – Validation report

Date: 2026-12-28 (workspace system date)
Scope: inspect Windows build prerequisites, audit open-source license/interface candidates, document Android USB lifecycle and official FR24 input support. No decoder or USB receive implementation was started.

## 1. Windows build environment

Checked executable lookup and common per-user/Program Files Android locations.

| Component | Observed result |
|---|---|
| Java/JDK | `java` and `javac` are not on PATH; no JDK installation found in probed standard locations. JDK 17 required for current AGP 8.7 line. |
| Android SDK | No Android SDK directory or `ANDROID_*` environment variables found in probed locations. |
| Android Gradle Plugin | Project declares AGP 8.7.3 in `build.gradle.kts`; not installed locally and not evaluated by a build. |
| Gradle | `gradle` not found. |
| Gradle Wrapper | `gradlew`, `gradlew.bat` and `gradle/wrapper/gradle-wrapper.jar` absent. |
| NDK | No SDK/NDK installation found. |
| CMake | `cmake` not on PATH and no executable found in the probed Visual Studio tree. |
| ADB/device | `adb` not found; no emulator/device check possible. |
| Local config | `local.properties` absent, which is normal until SDK is installed; no `sdk.dir` configured. |

**Wrapper decision:** Gradle 8.9 is the correct compatible version for AGP 8.7.3. A genuine Wrapper cannot be generated without an installed Gradle distribution: Gradle documents that `gradle :wrapper` generates the scripts and jar. I did not fabricate or partially create wrapper files. After installing Gradle 8.9, run in PowerShell from the project root:

```powershell
gradle wrapper --gradle-version 8.9 --distribution-type bin
```

Then use `./gradlew.bat` for all project builds and commit `gradlew`, `gradlew.bat`, and `gradle/wrapper/*`.

## 2. Build attempts and results

- `.\gradlew.bat assembleDebug`: **not run**; command failed because `gradlew.bat` is absent.
- `cmake --version`: **not run**; `cmake` command unavailable.
- `java -version`: **not run**; `java` command unavailable.
- `adb devices`: **not run**; `adb` command unavailable.
- Gradle assembleDebug: **no result**.
- CMake build: **no result**.
- JNI library inspection: **not possible**; no native output exists.
- Android instrumentation tests: **not run**; no toolchain/device/emulator.

These are environment blockers, not build failures of project source. No successful build is claimed.

### Exact Windows setup

1. Install Android Studio (official installer) and JDK 17 (Android Studio's bundled JBR can be used; otherwise install a JDK 17 distribution and set `JAVA_HOME` to its install directory and add `%JAVA_HOME%\bin` to PATH).
2. In Android Studio **Tools > SDK Manager > SDK Platforms**, install Android API 35. In **SDK Tools**, install Android SDK Platform-Tools, Android SDK Build-Tools, **NDK (Side by side)**, and CMake **3.22.1**. Accept SDK licenses.
3. Install Gradle **8.9** once using the official Gradle installation instructions (or a trusted package manager); make `gradle` available on PATH.
4. From the project root, generate the wrapper with the command above.
5. Set SDK location in Android Studio or create a machine-local `local.properties` containing `sdk.dir=C:\\Users\\<user>\\AppData\\Local\\Android\\Sdk` (do not commit that file). Optionally set `ANDROID_HOME` to that SDK path and add `platform-tools` to PATH.
6. Run:

```powershell
.\gradlew.bat --version
.\gradlew.bat assembleDebug
.\gradlew.bat :app:externalNativeBuildDebug
.\gradlew.bat connectedDebugAndroidTest
adb devices
```

`connectedDebugAndroidTest` needs a running emulator or attached Android device with USB debugging. Without one, build and test tasks must be reported separately.

## 3. License and RTL-SDR alternatives

Detailed matrix is in [LICENSES.md](LICENSES.md). Main results:

- Osmocom `rtl-sdr` is GPL-2.0-or-later and upstream includes Blog V4 support; standard open flow still needs Android fd integration verified.
- RTL-SDR Blog minimal fork explicitly includes V4 LO/input/notch changes and GPL-2.0 COPYING. NDK feasibility is plausible from C/CMake/autotools sources, but not tested.
- RTL-SDR Blog full fork is also GPL-2.0 and adds unrelated changes; minimal/upstream is easier to audit.
- `rtl-sdr-rs` declares MPL-2.0, documents R828D/V4 and an `open_with_fd()` path useful on Android. It is the strongest alternative candidate for avoiding direct librtlsdr linkage, but its source provenance, dependencies, exact ownership semantics, and Android-target build need review. No claim is made that this repo is validated on Android NDK.
- libusb is LGPL-2.1-or-later and upstream documents Android permission + `libusb_wrap_sys_device` integration. LGPL obligations remain for redistributed libusb. It does not erase librtlsdr's separate GPL obligations.
- SoapySDR core is Boost-1.0; SoapyRTLSDR is MIT but is an adapter relying on librtlsdr, so it does not remove librtlsdr license/USB issues.
- Process separation is a design option to review with counsel, not a guaranteed GPL workaround.

Project `LICENSE` remains MIT as requested. No dependency was added and no license was changed.

## 4. Android USB design

Expanded sequence and concurrency rules are in [USB_DESIGN.md](USB_DESIGN.md): Kotlin owns the connection, native receives a session fd, transfers are cancelled/drained and workers joined before close, detach invalidates the generation, and reattach opens a fresh permission/session. The ownership nuance is unresolved for a selected concrete libusb revision: if wrapping owns the fd, native must receive a `dup()` and close only that duplicate; it must never close the descriptor owned by `UsbDeviceConnection`.

## 5. Flightradar24 compatibility

The official FR24 feeder manual lists `sbs1tcp`, `beast-tcp`, `avr-tcp`, direct USB `beast`, and `dvbt` receiver types. For a standalone decoder it specifically directs users to `avr-tcp`; `beast-tcp` accepts a network-host/port, and the manual says only Beast binary output at 3 Mbit is supported. Thus a remote receiver over TCP is supported by documented FR24 input configuration.

The manual's supported OS list is Linux ARM, Raspberry Pi/BeagleBoard, x86 and x64. The official build-your-own path describes Pi/Linux deployment. I found no official documentation establishing an Android FR24 feeder app/client. Safe, documented architecture option: Android runs its own receiver server, while an officially supported Linux FR24 feeder connects over documented Beast TCP or AVR TCP. This project's server is not implemented and no FR24 proprietary code/protocol is used.

## 6. Files updated

- `ARCHITECTURE.md` — alternative and FR24 compatibility findings.
- `RISKS.md` — concrete environment, USB, licensing, FR24 blockers.
- `ROADMAP.md` — Stage 0.1 results and prerequisites.
- `LICENSES.md` — candidate comparison and distribution notes.
- `USB_DESIGN.md` — ownership, transfer stop, detach/reattach and thread synchronization design.
- `ETAPA_0_1_REPORT.md` — this report.

## 7. Remaining blockers

Removed: ambiguity around compatible Wrapper version (Gradle 8.9 for AGP 8.7), the documented Android USB fd path, major RTL-SDR license alternatives, and FR24's documented TCP input types.

Remaining: install Windows toolchain; generate real Wrapper; run Gradle/CMake/JNI/test tasks; confirm exact USB fd ownership and Android runtime behavior; decide license strategy before adding GPL-derived libraries; test documented FR24 network interoperability with officially supported Linux feeder software. No Stage 1 or receiver implementation has started.
