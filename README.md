# OpenADSB Feeder

<span style="color:red;"><strong>Upozornění: Tento nástroj běží na AI a já sám tomu úplně nerozumím. Používáš ho na vlastní riziko.</strong></span>

**OpenADSB Feeder** is an independent, open-source project for receiving ADS-B aircraft broadcasts with RTL-SDR hardware and exposing aircraft data locally. The initial hardware target is the RTL-SDR Blog V4 (R828D). The project does not use Flightradar24 proprietary code or undocumented protocols.

> **Development status:** early architecture and Android foundation only. Real SDR capture, ADS-B decoding, desktop UI, web UI, network outputs, and platform USB adapters are not implemented. The current Android screen is explicitly a DEMO.

## Project goals

- A portable C++17 core for IQ processing, Mode S/ADS-B decoding, CRC, DF17/DF18, ICAO/callsign and later CPR position handling.
- Separate SDR/USB adapters for Android, Windows, Linux and macOS.
- A native Android app using Kotlin, Jetpack Compose, Android USB Host API, a foreground service and JNI.
- A Qt 6 desktop UI for Windows 10/11, Linux and macOS.
- A local HTTP/REST and WebSocket interface that shares desktop application services with the Qt UI.
- Standard local outputs such as Beast TCP, SBS1/BaseStation and JSON; a documented AVR TCP compatibility profile is planned for supported feeder software.
- MIT-licensed project code, with third-party licenses preserved and reviewed before adding dependencies.

## Platform status

| Platform | Planned interface | Current status |
|---|---|---|
| Android | Kotlin + Compose + JNI | Demo screen and JNI smoke-test source only; no USB/SDR reception |
| Windows 10/11 | Qt 6 desktop + optional local web UI | Architecture only |
| Linux | Qt 6 desktop + optional local web UI | Architecture only |
| macOS | Qt 6 desktop + optional local web UI | Architecture only |

See [platform support](docs/PLATFORM_SUPPORT.md), [architecture](ARCHITECTURE.md), and [Stage 0.4 report](ETAPA_0_4_REPORT.md).

## Repository layout

```text
app/                 Android Gradle project (current demo)
core/                Shared C++17 core (planned)
sdr/adapters/        Platform-specific SDR backends (planned)
services/            Shared application services (planned)
desktop/qt/          Qt 6 desktop UI (planned)
web/                 Browser UI (planned)
tests/               Core and protocol tests (planned)
docs/                Architecture, API, USB and platform decisions
.github/workflows/   CI configuration
