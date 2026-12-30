# OpenADSB Feeder architecture

## Product shape

Target is a multiplatform receiver for Android, Windows 10/11, Linux and macOS. A platform-neutral C++17 core is intended to own DSP, Mode S/ADS-B decoding, aircraft state and stable domain events. Platform adapters provide SDR/USB access and lifecycle. Desktop gets a Qt 6 UI and local web interface backed by shared application services. Android keeps Kotlin + Compose and its Android USB Host adapter, connecting to the shared core through JNI.

The current implementation is an early foundation. Android Compose is an explicitly labeled DEMO with a local-only status toggle and a manual, user-confirmed station settings screen backed by one local SQLite table. Station input calls shared C++ validation over JNI. The dependency-free C++17 core implements station-coordinate validation/geodesics, partial DF17 decoding for identification, airborne position/altitude, surface position fields and TC19 velocity, global airborne CPR, reference-based surface CPR, a bounded serialized aircraft tracker and a 2 MS/s IQ-to-DF17 software demodulator. Synthetic IQ and public CPR/velocity vectors have source tests, but no build has been run here. A portable SDR backend/device contract and test-only fake exist; Android CMake links the shared core. A Qt desktop shell can replay raw IQ files and view decoded aircraft but is unbuilt; no concrete SDR backend, broader application database, web UI/server, networking or USB implementation exists.

## Module boundaries

- **OpenADSB Core (C++17, portable):** station location validation/distance/bearing, partial DF17 CRC/field extraction, global airborne and reference-based surface CPR, TC19 velocity fields, bounded aircraft state and a basic 2 MS/s IQ magnitude/PPM path are implemented in source with deterministic reference vectors. IQ tests include a public BSD-3-Clause capture replay through `ReceiverPipeline`; its measured counts are unknown until CTest runs. DSP assumes correctly timed samples and supports only 112-bit DF17, not complete ADS-B. Tests have not been built/run here. Public headers do not expose OS, USB, Qt, HTTP, JNI or socket types.
- **SDR API (portable contract):** backend enumeration, device information, open/configure/start/stop/status and sample-read contract are declared. Device-specific transport remains below this seam; there is no backend implementation.
- **SDR platform adapters:** Android UsbManager + UsbDeviceConnection + JNI-owned session; Windows, Linux and macOS backends. Do not assume one USB driver implementation works unchanged everywhere.
- **Application Services:** configuration, receiver session, aircraft snapshots, statistics, logs/diagnostics and transport-neutral events remain planned.
- **Network adapters:** Beast, SBS1/BaseStation, JSON REST and WebSocket remain planned; formats and service compatibility must be verified before implementation.
- **Desktop Qt 6 app:** an optional Qt Widgets shell links the shared C++ core and can replay headerless 2 MS/s unsigned IQ files into the tracker. Its map view plots decoded coordinates without basemap tiles. It has no live receiver service. Qt remains optional and is not a dependency of core or SDR code.
- **Web UI:** planned presentation layer; no server or browser app exists.
- **Android app:** Kotlin + Compose DEMO. Kotlin will own USB permission and foreground-service lifecycle and invoke core via JNI; those features are not implemented.

## Data flow target

`Platform SDR Adapter → IQ block stream → OpenADSB Core → typed frame/aircraft events → Application Services / Aircraft State → [Qt UI, REST/WebSocket, Beast, SBS1]`.

No network/Qt/Android code may call decoder internals. Network output will subscribe to typed events/snapshots and cannot influence decoding.

## Web security defaults

Any future HTTP/WebSocket server must bind to loopback by default. LAN binding requires an explicit user setting and visible enable action; never configure router port forwarding or internet exposure. Remote mode requires authentication for mutations, authenticated WebSocket sessions, origin/CSRF checks, bounded request sizes and TLS when used beyond a trusted local segment. Secret storage is platform-specific and secrets are never logged.

## Current and planned layout

```text
app/                         # existing Android demo
core/include/openadsb/       # station, DF17, CPR, tracker and IQ APIs
core/src/                    # station, partial DF17, CPR, tracker and IQ code
sdr/include/openadsb/sdr/    # portable SDR device/backend contract implemented
sdr/adapters/{android,...}/  # platform backends planned
services/                    # app facade, config and network services planned
desktop/qt/                  # optional Qt 6 shell linked to shared core
web/                         # browser client planned
tests/core/                  # station, protocol, tracker and synthetic IQ tests
docs/                        # architecture, API, platform and decisions
```

Existing files were not moved. No third-party library was vendored. The optional desktop target requires an installed Qt 6 Widgets package. The MIT project license is unchanged. The C++ core has CMake tests and is linked by the Android CMake target, but neither a local C++ nor Android build could be run in the current environment. No hardware status is upgraded by this architecture work.
