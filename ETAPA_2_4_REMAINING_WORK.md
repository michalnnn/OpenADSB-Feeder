# Etapa 2.4 Remaining Work

## Blockers to a live Android receiver

1. Provide a reachable external rtl_tcp server and verify the Android endpoint. The emulator cannot reach a host-side server through its own `127.0.0.1`; configure a reachable host explicitly and keep the server bound/restricted according to the host's security needs.
2. Run an end-to-end session with IQ blocks on Android. Verify sample counters, CRC-valid DF17, decoded messages, aircraft rows and stale expiry with the UI.
3. Repeat notification, foreground-service, process recreation and repeated Start/Stop checks on a physical Android device.
4. Verify with a physical RTL-SDR only after connecting an actual supported rtl_tcp source. The current Android path is network rtl_tcp, not direct USB.
5. Investigate the existing local capture's zero valid DF17 results with additional measured RF evidence. Do not tune DSP thresholds from candidate counts alone.

## Quality follow-ups

- Android JVM unit tests currently report `NO-SOURCE`; decide whether to add focused parser/state unit tests in addition to the passing instrumentation coverage.
- Review 5 lint dependency-age recommendations against the project's pinned AGP/Kotlin/SDK compatibility before any dependency change.
- Add an application icon only when approved project artwork is available; none was present during this stage.
- Configure a map provider and review its license/network/privacy terms before adding map tiles or SDK.
- Linux/macOS CMake, Qt and other desktop targets were not tested in this Windows session.

## Current functionality vs future work

The Android app can launch, show receiver status, request notification permission, run its connectedDevice foreground service and handle an unavailable rtl_tcp endpoint without displaying false LIVE data. It has a real aircraft-list/detail data path and an explicit map-provider empty state. A live IQ session, live ADS-B aircraft on Android, physical handset verification, Android USB support, map basemap, Qt desktop and web integration remain unverified or planned.
