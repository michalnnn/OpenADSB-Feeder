# ETAPA 0.4 – Multiplatform architecture report

Date: 2026-12-28

## Scope and implementation status

This stage records the requested multiplatform target and boundaries. It changes documentation only; it does not add source modules, dependencies, directories, binaries, or implementations. No existing Android file or project license was changed.

Already present: Android Gradle project, Kotlin/Compose status-only DEMO, placeholder Android service, tiny C++ JNI self-test marker and its instrumented test source. Still absent: SDR/USB integration, ADS-B decoder/CRC/CPR, Qt desktop UI, web frontend/server, network outputs, platform adapters, root CMake superbuild, CI and a working local Gradle toolchain. Stage 0.3 remains pending the user's license approval and has no successful build result.

## Target architecture

- **OpenADSB Core (C++17):** portable IQ input, demodulation, DF17/DF18, CRC, ICAO/callsign, CPR, aircraft state and immutable domain events. It has no OS, USB, Qt, HTTP, JNI or socket dependency.
- **SDR contract:** common discovery/configuration/session/sample interface. Device and OS handle access is behind per-platform adapters.
- **Platform SDR adapters:** Android UsbManager/UsbDeviceConnection plus JNI; independent Windows, Linux and macOS paths. The Android fd path is not a desktop implementation.
- **Application Services:** one desktop application/service facade and aircraft/config state. Qt and web use the same instance and domain model.
- **Desktop Qt 6:** presentation surface only; never a dependency of Core.
- **Local web surface:** HTTP REST + WebSocket, served by the desktop process and using the same application services as Qt. Default bind is localhost; LAN exposure is an explicit opt-in with authenticated admin access.
- **Android:** preserve Kotlin + Compose, USB Host API and Foreground Service plan; Kotlin owns platform lifecycle and calls the portable Core over JNI.
- **Network adapters:** Beast TCP :30005, SBS1/BaseStation :30003, JSON REST/WebSocket; plan AVR-TCP output as the published FR24-compatible path for a standalone decoder.

The proposed project directory layout is in `ARCHITECTURE.md` and `docs/PLATFORM_SUPPORT.md`. It is only a future map: no directories were created or moved.

## Shared and platform-specific work

**Shared:** Core DSP/decoder/CRC/CPR, DTOs and event semantics, aircraft state, config schema, network serializers, REST/WebSocket contracts and portable tests.

**Platform-specific:** USB permission and driver code, native handle ownership, Android lifecycle/JNI, desktop startup/OS signals, secure secret storage, UI, app packaging/signing and support policy. A shared SDR interface does not mean one USB backend can be reused unchanged.

## Public API and data flow

`docs/CORE_API.md` proposes a versioned source-level C++17 API. It accepts short-lived borrowed IQ views and returns owned snapshots/events. Core has an explicitly serialized processing model and no hidden network/device ownership. A C ABI façade is a later option only if external binary plugins need it.

Data flow: `platform adapter → IQ → Core → typed aircraft/frame events → Application Services → Qt / web / Beast / SBS1 / AVR / JSON`.

## Libraries and license position

No candidate was selected or added. The audit is in `LICENSES.md`:

- Osmocom librtlsdr has upstream V4 support and is GPL-2.0-or-later; its Android permission-FD path still needs proof and GPL distribution compatibility must be resolved.
- RTL-SDR Blog minimal is GPL-2.0 and explicitly has R828D V4 changes. Full fork is also GPL-2.0.
- libusb is LGPL-2.1-or-later and documents Android, Windows, Linux and macOS support, but is a USB transport layer rather than a tuner driver.
- rtl-sdr-rs declares MPL-2.0 and documents R828D/V4 plus an Android fd API; build, provenance, dependency and fd semantics remain unverified.
- Qt 6 offers LGPLv3/GPLv3/commercial licensing by component. The Qt HTTP Server module is GPLv3 for open-source Qt users, so it is not included in this MIT-preserving target without a separate license decision.
- Vue/React and Leaflet are only frontend candidates; no framework or tile provider is chosen.

Project MIT license is unchanged.

## FR24 compatibility

FR24's official feeder manual lists `beast-tcp` and `avr-tcp`; it says a standalone dump1090/other software demodulator should use `avr-tcp`. The architecture therefore retains required Beast/SBS/JSON services and plans a standard AVR TCP compatibility profile. This is format-level interoperability with the documented feeder input, not a proprietary integration. FR24's manual lists Linux platforms for its feeder; it does not establish an official Android feeder app. Network flow is unimplemented and untested.

## Build and platform requirements

- Android: JDK 17, Gradle/Wrapper compatible with declared AGP 8.7.3, API 35, NDK, CMake 3.22.1.
- Windows desktop: MSVC 2022 and CMake with matching Qt 6 kit. Qt 6.12 documentation says that series is the last to support Windows 10.
- Linux desktop: GCC/Clang, CMake, Qt 6 on a declared supported distro baseline.
- macOS desktop: Xcode/Clang, CMake, Qt 6; test x86_64 and arm64 or a universal app.
- Future CI: separate platform jobs and pinned SDK/compiler/dependency versions. No workflow exists today.

## Risks and recommended sequence

1. Resolve Stage 0.3 environment/license gate and produce a successful Android baseline build.
2. Review/finalize Core API and synthetic-IQ test boundary.
3. Decide distribution licensing and select a V4 backend only after source, transitive licenses, target builds and Android fd ownership are audited.
4. Implement one SDR adapter at a time with real V4 hardware tests.
5. Implement shared service/data model, decoder stages and independent protocol serializers.
6. Add Qt UI and local web server/client over the same services; remote web access remains explicit opt-in.
7. Verify Beast/SBS/AVR/JSON and FR24 documented interop, then add packaging and CI matrix.

## Documentation updated/created

Updated: `ARCHITECTURE.md`, `ROADMAP.md`, `RISKS.md`, `LICENSES.md`, `USB_DESIGN.md`.

Created: `docs/PLATFORM_SUPPORT.md`, `docs/DESKTOP_ARCHITECTURE.md`, `docs/WEB_INTERFACE.md`, `docs/CORE_API.md`, `docs/ADR/0001-multiplatform-architecture.md`, this report.

## Decisions intentionally left open

No RTL-SDR/USB library, Qt minor release, HTTP/WebSocket server library, frontend framework, map tile provider, authentication technology, AVR port/framing detail, or license change was finalized. Each needs its own build/license/protocol review. No follow-up implementation stage was started.

## Primary references consulted

- [Qt licensing](https://doc.qt.io/qt-6/licensing.html) and [Qt supported platforms](https://doc.qt.io/qt-6/supported-platforms.html)
- [RTL-SDR Blog minimal fork](https://github.com/rtlsdrblog/rtl-sdr-blog-minimal) and [Osmocom RTL-SDR](https://github.com/osmocom/rtl-sdr)
- [libusb platform support](https://libusb.info/) and [Android integration guide](https://github.com/libusb/libusb/blob/master/android/README)
- [rtl-sdr-rs repository/API](https://github.com/ccostes/rtl-sdr-rs)
- [Vue license](https://github.com/vuejs/core/blob/main/LICENSE), [React license](https://github.com/facebook/react/blob/main/LICENSE), [Leaflet license](https://github.com/Leaflet/Leaflet/blob/main/LICENSE)
- [Official FR24 feeder manual](https://www.flightradar24.com/blog/wp-content/uploads/2023/02/fr24feed-manual.pdf)
