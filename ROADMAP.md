# Roadmap

## Stage 0 — Android foundation

Current Android code is a Compose demo with manual station settings and a placeholder service. JNI exposes station validation; it does not receive SDR data.

## Stage 0.1 — research and USB design

Architecture and license notes exist. No RTL-SDR/libusb source or binary is integrated.

## Stage 0.2 / 0.3 — Windows build environment

The host inventory found missing Android/JDK/build tools. Stage 0.3 report says installation is waiting on the user's review/approval of package and Android SDK license terms. No packages were installed, wrapper generated, or build run. Resolve those approvals and validate the Android baseline before beginning platform implementation.

## Stage 0.4 — multiplatform architecture baseline

Target Android, Windows 10/11, Linux and macOS with a portable C++17 core, distinct SDR adapters, Android Compose UI, Qt desktop UI, and local web UI sharing desktop services. See `ETAPA_0_4_REPORT.md` and `docs/ADR/0001-multiplatform-architecture.md`. No modules or dependencies were implemented in this stage.

## Recommended implementation sequence after approval

1. Resolve Android build environment and reproduce the current demo/native build.
2. Define and review Core public API and deterministic synthetic-IQ tests; implement the platform-neutral core before USB hardware code.
3. Decide dependency/distribution licensing and select an RTL-SDR Blog V4-capable backend only after NDK/Windows/Linux/macOS build and Android FD ownership prototypes.
4. Implement one host adapter at a time; first Android USB permission/start-stop-detach tests or one desktop reference backend (select explicitly).
5. Add application services, aircraft repository semantics, decoder/CPR stages, and capture/test tooling incrementally.
6. Add a desktop Qt UI after the core/service boundary is stable.
7. Add local HTTP/REST/WebSocket server and browser UI; keep localhost-only default and user-opt-in remote access.
8. Add Beast TCP, SBS1, AVR TCP compatibility and JSON with protocol tests; verify FR24 interoperability using official feeder software.
9. Add platform packaging and CI matrix for Android, Windows, Linux and macOS; claim support only for tested builds/devices.

## Stage 1.0 progress

The portable foundation includes station-location validation/geodesics, CRC-checked partial DF17 decoding, global airborne CPR, reference-based surface CPR, TC19 velocity fields, a bounded aircraft tracker, unsigned IQ conversion and a streaming 2 MS/s magnitude/PPM path. Surface CPR and velocity reference assertions have been added during Etapa 1.3, but they have not been compiled or run because CMake and a C++ toolchain are unavailable. Android has manual station settings persisted in a local SQLite table, a dark demo dashboard and navigation whose non-demo screens disclose unavailable features. An optional Qt desktop shell includes raw IQ file replay, aircraft list/detail, and a coordinate plot through the shared core, but the Qt target is not built here. A Linux/Windows/macOS core CI job exists only as a local uncommitted workflow edit. Broader Mode S support, receiver hardware, GPS/geographic map data, services, authenticated web UI, desktop persistence, outputs and all concrete hardware backends remain incomplete and unverified.

## Stage 1.1 validation progress

The audit corrected the altitude decoder so a metric M-bit field is not interpreted with the 25-foot Q-bit formula. A regression assertion and a replay test for the approved public `dump1090` IQ fixture were added, with its BSD-3-Clause notice kept separate from the unchanged project MIT license. The exact Android NDK version used by CI is now pinned in the app Gradle configuration. None of these C++ or Android tests/builds could run locally: Visual Studio is installed without its MSVC/CMake components, and the Android/JDK/Gradle toolchain is absent. See `ETAPA_1_1_REPORT.md` for exact checks and blockers.
