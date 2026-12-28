# ADR 0001: Multiplatform architecture

- Status: accepted as a target direction for Stage 0.4; individual dependency and license choices remain open.
- Date: 2026-12-28

## Context

The project began as an Android-only skeleton. The product goal now includes Android, Windows 10/11, Linux and macOS, with a Qt desktop UI and a browser UI. OpenADSB Core should be portable C++17 and keep platform APIs and UI frameworks out of the ADS-B domain layer. The project license remains MIT.

## Decision

1. Keep Android's existing Kotlin/Compose Gradle app and isolate Android USB Host/Foreground Service/JNI behavior in its adapter.
2. Define a portable C++17 Core API and typed domain events; use CMake for the shared native code. Public core headers have no Qt, OS, USB, network or JNI types.
3. Implement separate host USB/SDR adapters per OS behind one SDR contract. Android's granted `UsbDeviceConnection` FD path is not reused as a desktop implementation.
4. Desktop Qt 6 UI and local HTTP/WebSocket UI share one desktop `ApplicationServices` instance and aircraft/config model.
5. Keep Beast TCP, SBS1 TCP and JSON service adapters independent of decoder. Plan an AVR TCP output profile because FR24 documents `avr-tcp` for standalone demodulators; use only published standard formats.
6. Default web binding is localhost; remote binding is an explicit opt-in with authenticated admin access.
7. No SDR, Qt, web server, map, or other large dependency is selected or added by this ADR. MIT project license is unchanged.

## Consequences

- Core algorithms and state model can be reused across four targets; platform UI, USB, packaging and secure storage remain separate.
- Qt's open-source license obligations must be respected. Avoid modules that are GPL-only for an MIT distribution unless a new license decision is made; current Qt licensing lists Qt HTTP Server as GPLv3.
- GPL librtlsdr is not yet approved for this MIT project. V4 support and multiplatform buildability do not remove its license issue. Evaluate the MPL-2.0 Rust candidate and other backends, but do not integrate before provenance/build/USB/lifecycle/license review.
- Web client framework and server library stay undecided; tile-provider terms need separate review.
- Each platform needs its own build and real-hardware test job before claiming support.

## Alternatives considered

- Android-only architecture: rejected as no longer matching project strategy.
- Qt inside Core: rejected because it couples ADS-B logic to desktop UI/build dependencies and excludes the clean Android JNI boundary.
- One USB implementation for every OS: rejected because Android permission/FD ownership and desktop OS driver paths differ.
- Immediate Qt/web/library integration: deferred because it adds dependencies and license decisions not required for this architecture stage.
