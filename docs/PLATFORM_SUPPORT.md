# Platform support plan

All rows below describe intended support, not current implemented/tested support. Current implementation is Android DEMO only; actual device reception and all desktop/web targets are absent.

| Platform | Intended UI / service | USB and SDR adapter | C++ build toolchain | Support notes |
|---|---|---|---|---|
| Android | Kotlin, Jetpack Compose, Android Foreground Service | Android USB Host permission + `UsbDeviceConnection`; JNI passes fd to an Android-aware native backend. Separate lifecycle implementation. | Android Gradle Plugin + Gradle Wrapper, JDK 17, Android SDK, NDK, CMake 3.22.1. | API 35 currently declared. NDK version still unpinned. Device-level USB/OTG tests required. |
| Windows 10/11 x64 | Qt 6 desktop UI; local HTTP/WebSocket server | Windows-specific driver/backend, likely libusb/WinUSB route after evaluation; do not use Android fd design. | MSVC 2022 + CMake; Qt 6 kit matching MSVC. Qt 6.12 docs list Windows 10 1809+ and Windows 11; Qt 6.12 is the last Qt version that supports Windows 10. | Keep Win10 support policy explicit and select a Qt version accordingly. USB driver/permissions/packaging require device testing. |
| Linux x86_64 (initial desktop baseline) | Qt 6 UI; local HTTP/WebSocket server | Linux libusb/udev permissions or a separately selected backend. | GCC/Clang + CMake + Qt 6; package against a documented baseline such as a supported Ubuntu LTS. | Add distro-specific udev and package guidance only after the backend is chosen. Do not require root for normal operation. |
| macOS x86_64 + arm64 | Qt 6 UI; local HTTP/WebSocket server | macOS-specific libusb/IOKit/backend behavior and device permission behavior must be validated independently. | Xcode/Clang + CMake + Qt 6; build native architecture or a tested universal binary. | Verify notarization/signing and USB entitlement/driver behavior; no macOS support claimed yet. |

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

## Build/CI plan

CMake owns portable C++ Core and desktop native components. Android Gradle invokes the same CMake project through NDK. Desktop Qt targets consume the CMake Core target. Separate CI jobs should build Windows/MSVC, Linux/GCC, macOS/Clang, and Android ABIs, plus run core tests and package smoke checks. Pin compiler/Qt/NDK versions and cache only reproducible artifacts. GitHub Actions is a future decision; no workflow is created now.
