# Platform support plan

The portable C++ core contains station-location logic, partial DF17 CRC/identification/airborne-position/surface-field/TC19-velocity decoding, airborne and reference-based surface CPR, tracker and IQ file-path code. Source presence is not build verification. The Android app is still a DEMO. No SDR reception, concrete device backend, complete ADS-B decoder, desktop UI or web server is hardware tested.

| Platform | Intended UI / service | USB and SDR adapter | C++ build toolchain | Support notes |
|---|---|---|---|---|
| Android | Kotlin, Jetpack Compose, Android Foreground Service | Android USB Host permission + `UsbDeviceConnection`; JNI passes fd to an Android-aware native backend. Separate lifecycle implementation. | Android Gradle Plugin 8.7.3, Gradle 8.9, JDK 17, Android SDK 35, NDK 27.0.12077973, CMake 3.22.1. | API 35 declared. CMake source links the portable core; current Windows environment lacks the Android toolchain, so APK/JNI and device execution remain unverified. No USB backend is implemented. |
| Windows 10/11 x64 | Qt 6 desktop UI; local HTTP/WebSocket server | Windows-specific driver/backend, likely libusb/WinUSB route after evaluation; do not use Android fd design. | MSVC 2022 + CMake; Qt 6 kit matching MSVC. | Shared C++ core and CTest were verified locally in Release x64 during Etapa 1.5. Qt UI, USB driver/permissions and packaging still need separate builds and device testing. |
| Linux x86_64 (initial desktop baseline) | Qt 6 UI; local HTTP/WebSocket server | Linux libusb/udev permissions or a separately selected backend. | GCC/Clang + CMake + Qt 6; package against a documented baseline such as a supported Ubuntu LTS. | Cross-platform CMake/CTest workflow is configured; no Linux build result is claimed from this local Windows run. No root requirement is intended for normal operation. |
| macOS x86_64 + arm64 | Qt 6 UI; local HTTP/WebSocket server | macOS-specific libusb/IOKit/backend behavior and device permission behavior must be validated independently. | Xcode/Clang + CMake + Qt 6; build native architecture or a tested universal binary. | Cross-platform CMake/CTest workflow is configured; no macOS build result is claimed from this local Windows run. Verify notarization/signing and USB entitlement/driver behavior. |

## Shared versus platform-specific

**Share:** C++17 domain model and ADS-B Core, decoder/CRC/CPR algorithms, aircraft repository semantics, config schema, network protocol serializers, HTTP/WebSocket route contract, tests and documentation.

**Implement separately:** USB permission/open/lifecycle, OS device enumeration and driver access, Android service/JNI bridge, desktop process startup/signals, secure secret storage, packaging/signing, and UI presentation. The SDR interface is common; the USB mechanism is not presumed common.

## Candidate external library findings

- `librtlsdr` is C/CMake-oriented and upstream includes Blog V4/R828D changes. Linux, Windows, macOS build feasibility is plausible, but each target and Android fd path must be compiled and tested. License is GPL-2.0-or-later.
- RTL-SDR Blog minimal fork explicitly lists V4 LO/input/notch changes, is GPL-2.0, and has CMake/autotools files. Cross-platform source build does not itself prove a supported binary or Android backend.
- `libusb` documents Windows, Linux, macOS and Android support under one C API. Android additionally uses Android's granted USB fd path; desktop OS backends are independent. License LGPL-2.1-or-later.
- `rtl-sdr-rs` advertises R828D and an fd-open API useful on Android; it declares MPL-2.0. Android/NDK and desktop target build, dependency provenance, and ownership have not been independently validated.
- SoapySDR/SoapyRTLSDR is an abstraction/plugin route, not a replacement driver choice. RTL plugin dependency/license closure still needs review.

No SDR dependency is selected or integrated in this stage. See `LICENSES.md`.

## Build/CI status

CMake owns the portable C++ Core and Android Gradle invokes its target through NDK. The Windows C++ core and CTest passed locally in Etapa 1.5. The Android workflow configures a CMake core test matrix for `ubuntu-latest`, `windows-latest` and `macos-latest`; no remote workflow result is claimed here. Qt targets, SDR backends and package smoke tests remain future work.
