# OpenADSB Feeder architecture (Stage 0.4 target)

## Product shape

Target is a multiplatform open-source receiver for Android, Windows 10/11, Linux and macOS. A platform-neutral C++17 OpenADSB Core owns DSP, Mode S/ADS-B message decoding, CRC, aircraft state and stable domain events. Platform adapters provide SDR/USB access and lifecycle. Desktop gets a Qt 6 UI and a local web interface backed by the same application services. Android keeps the current Kotlin + Compose application and its own Android USB Host adapter, connecting to the same core through JNI.

This is a target design only. Current source still consists of the original Android Compose DEMO, placeholder Android service, and a tiny JNI marker/self-test. There is no SDR, ADS-B decoder, Qt app, web UI/server, networking, or USB implementation.

## Proposed module boundaries

- **OpenADSB Core (C++17, portable):** accepts IQ blocks via a narrow input interface; DSP/demodulation; DF17/DF18, CRC, ICAO/callsign and CPR; aircraft state and snapshots/events. No OS, USB, Qt, HTTP, JNI or socket types in public headers.
- **SDR API (portable contract):** enumerate/open/configure/start/stop/status and sample delivery. Device-specific transport remains below this seam.
- **SDR platform adapters:** Android UsbManager + UsbDeviceConnection + JNI-owned session; Windows backend; Linux backend; macOS backend. Do not assume one USB driver implementation works unchanged everywhere.
- **Application Services (portable domain-facing facade):** configuration, receiver session, aircraft snapshots, statistics, logs/diagnostics and transport-neutral events. Both Qt GUI and desktop HTTP/WebSocket server use this facade.
- **Network adapters:** serializers and listeners independent of the decoder: Beast TCP :30005, SBS1/BaseStation :30003, JSON REST/WebSocket. Add an AVR-TCP output compatibility profile for a documented FR24 input mode; framing/port specifics are to be pinned to the official format documentation before implementation.
- **Desktop Qt 6 app:** presentation only. Calls Application Services through the public core/service interface; Qt is not a dependency of core or SDR code.
- **Desktop web app/server:** HTTP serves local UI and REST; WebSocket publishes live aircraft/events. Uses the same Application Services instance as Qt, not a second decoder/repository.
- **Android app:** existing Kotlin + Compose surface; Kotlin owns USB permission and Foreground Service lifecycle and invokes core via JNI. Android-specific UI/service code remains isolated.

## Public core API direction

See [docs/CORE_API.md](docs/CORE_API.md). Use a versioned C++17 header API with opaque implementation and typed values/events. Keep platform handles out of public API; inject IQ blocks or an `ISampleSource` abstraction. Promise source/API compatibility for a documented major version, not cross-compiler binary ABI compatibility. If independently versioned shared-library/plugin ABI is later needed, add a small versioned `extern "C"` façade with opaque handles.

## Data flow

`Platform SDR Adapter → IQ block stream → OpenADSB Core → typed frame/aircraft events → Application Services / Aircraft State → [Qt UI, REST/WebSocket, Beast, SBS1, AVR]`.

No network/Qt/Android code may call decoder internals. Network output subscribes to typed events/snapshots and cannot influence decoding.

## Web security defaults

Bind HTTP/WebSocket to loopback only by default. LAN binding requires an explicit user setting and a visible warning/enable action; never configure router port forwarding or internet exposure. Remote mode requires authentication for mutations, authenticated WebSocket sessions, origin/CSRF checks, bounded request sizes, and TLS when used beyond a trusted local segment. Read-only telemetry and admin/configuration routes have separate authorization. Secret storage is platform-specific and not logged.

## Proposed directory layout (not created in Stage 0.4)

```text
app/                         # preserve current Android Gradle project
core/include/openadsb/       # public domain/API headers
core/src/                    # DSP, decoder, CRC, CPR, aircraft state
sdr/include/openadsb/sdr/    # portable SDR contract
sdr/backends/android/        # Android-only adapter and JNI integration
sdr/backends/windows/        # Windows adapter
sdr/backends/linux/          # Linux adapter
sdr/backends/macos/          # macOS adapter
services/                    # app facade, config, network protocol adapters
desktop/qt/                 # Qt 6 desktop UI (future)
web/                        # web client assets (future; framework undecided)
server/                     # HTTP/WebSocket host (future; library undecided)
docs/                        # architecture, platform, API and decisions
```

The leading space before `desktop` above is visual indentation only; intended path is `desktop/qt/`. The current Android project stays at `app/`. This proposed layout is documentation only; no directories or source modules were moved or added.

## Stage 0.4 constraints

No Qt, web, SDR, core, or networking dependency was added. MIT project license is unchanged. The environment preparation from Stage 0.3 is still waiting for the user's license approval; no build status is upgraded by this architecture work.
