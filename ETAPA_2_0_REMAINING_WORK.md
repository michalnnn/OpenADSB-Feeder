# Etapa 2.0 – Remaining work

Stage status: **INCOMPLETE**. The tested addition is an external rtl_tcp `ISdrDevice` adapter with loopback tests. It does not complete the requested four-platform product.

## Priority 1: prove physical reception and decode

- Connect the V4L Lite to a separately installed rtl_tcp server and exercise the adapter. No server listened on local port 1234 in this pass, so real-hardware verification is NOT RUN.
- Investigate why the supplied real capture still produces zero CRC-valid DF17. Do not tune thresholds without RF evidence; compare captures to an independent decoder and inspect RF settings/antenna/interference.
- Run a bounded sustained test plus disconnect/reconnect against hardware. Record command values and capture hash.
- The current `rtl_tcp` route is external-process integration only. Direct USB, USB discovery and USB permissions are absent.

## Priority 2: Android application

- Obtain/enable a project Gradle 8.9 wrapper or an approved local Gradle 8.9 executable; do not install or accept SDK licenses automatically.
- Build the debug APK/JNI and run JVM, lint and instrumentation tasks. No Gradle executable/wrapper or connected device was available for this pass.
- Replace the placeholder receiver service with a worker owning a selected `ISdrDevice`, cancellation, foreground-service notification and safe lifecycle.
- Implement USB Host permissions/descriptor ownership before claiming direct SDR support; connect state to Compose using lifecycle-aware state.
- Implement a real map using a reviewed provider/offline policy, aircraft list/detail, station controls and diagnostics. Do not show demo values as live.

## Priority 3: desktop

- Qt 6 was unavailable. Build existing Qt shell on Windows, Linux and macOS first.
- Add a background worker that uses the shared adapter/core, then connect live status, aircraft list/detail and map UI. Ensure UI thread is never blocked.
- Add persistence, configuration and packaging only after the actual build path is verified.
- Linux udev and macOS USB/signing behavior require separate platform-specific validation.

## Priority 4: shared outputs and web services

- Design one service layer over the shared aircraft snapshot and station config.
- Implement local REST/JSON and WebSocket with loopback default, bounded clients/messages, explicit LAN opt-in and authentication before any remote bind.
- Add SQLite retention for aircraft history and configuration.
- Implement documented Beast and SBS/BaseStation output profiles with protocol-level tests and reconnect limits.
- Research FR24 or other feeder integration only from official documented interfaces; do not invent or reverse engineer a protocol.

## Priority 5: decoder and device expansion

- Complete Mode S/DF coverage and field validity semantics; add independent reference vectors and realistic IQ captures.
- Keep direct RTL-SDR, SDRplay, Airspy, HackRF, SoapySDR modules, LimeSDR and USRP separate until exact licenses and platform APIs are reviewed.
- Do not infer V4, Android, Linux or macOS hardware support from the rtl_tcp loopback test.

## Validation blockers

| Area | Remaining blocker | State |
|---|---|---|
| Windows C++ core/adapter | None for the local configuration tested | BUILD VERIFIED, TESTED |
| License notice script | None; exact script passed | TESTED |
| Linux/macOS | No local host run; hosted workflow not triggered for these changes | NOT RUN |
| Android | No Gradle 8.9 executable/wrapper; no connected device | NOT RUN |
| Qt | Qt 6 Widgets/qmake absent | NOT RUN |
| Hardware | No rtl_tcp listener or receiver process available during the run | NOT RUN |
| Web/network outputs | Product services do not exist | PLANNED |
| Distribution | No packages/APK produced or tested | NOT RUN |

## Next concrete acceptance gates

1. Run Linux and macOS CMake build/CTest in CI and retain artifact logs.
2. Run Android configure/build/test on a license-ready runner and a device; avoid auto-accepting SDK terms.
3. Run loopback adapter test on the CI OS matrix.
4. Execute the hardware capture/replay/independent-decoder sequence described in `ETAPA_2_0_HARDWARE_VERIFICATION.md`.
5. Only then integrate a receiver worker into one UI and report that platform independently.