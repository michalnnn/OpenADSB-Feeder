# Roadmap

## Stage 0 — Android foundation

Current code is an Android Compose DEMO, placeholder service, CMake JNI self-test marker and Android instrumented test. It does not receive SDR data.

## Stage 0.1 — research and USB design

Architecture and license notes exist. No RTL-SDR/libusb source or binary is integrated.

## Stage 0.2 / 0.3 — Windows build environment

The host inventory found missing Android/JDK/build tools. Stage 0.3 report says installation is waiting on the user's review/approval of package and Android SDK license terms. No packages were installed, wrapper generated, or build run. Resolve those approvals and validate the Android baseline before beginning platform implementation.

## Stage 0.4 — multiplatform architecture (current)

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

No Stage 1+ work is started by this roadmap update.
