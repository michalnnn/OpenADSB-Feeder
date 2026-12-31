# OpenADSB Feeder architecture

## Product shape

OpenADSB Feeder is a multiplatform ADS-B receiver project. The Android app is the first UI with a runnable receiver control path. Windows, Linux and macOS desktop applications, web services and direct USB adapters remain future work.

## Current implementation

- **Shared C++17 core:** station coordinate validation/geodesics, partial CRC-checked DF17 decoding, selected identification/altitude/velocity fields, airborne and reference-based surface CPR, aircraft tracking, and a streaming 2 MS/s unsigned 8-bit interleaved I/Q demodulation path.
- **SDR transport:** a project-authored RtlTcpDevice adapter connects to a separately run rtl_tcp TCP service. It is not a USB driver and does not bundle or launch an rtl_tcp executable.
- **Android:** Kotlin/Compose UI, ReceiverService foreground service, C++ session worker and JNI bridge. Android CMake includes the same core target used by standalone CMake. Receiver statistics and bounded aircraft summary rows flow from the core to Kotlin. The service reports LIVE only when recent real IQ samples have arrived.
- **Aircraft UI:** list/detail data comes from decoded tracker records. Missing fields are omitted. The map shows valid decoded coordinates only and reports that no map provider or basemap is configured. The demo panel is separate and does not generate receiver aircraft.
- **Desktop:** the optional Qt shell can replay a raw IQ file through the shared core, but is not connected to a live receiver and has not been built in this release.
- **Web:** the browser UI and HTTP/WebSocket services are planned and not implemented.

## Receiver data flow

External rtl_tcp TCP service → RtlTcpDevice / rtl_tcp client → native receiver session worker → bounded U8 IQ blocks → shared ReceiverPipeline → DF17 decoder / CPR / tracker → JNI snapshot → ReceiverService StateFlow → Compose dashboard, aircraft list and detail.

The Android app's default endpoint is 127.0.0.1:1234. On a phone, loopback means the phone. The app does not discover a host computer or SDR automatically.

## Boundaries and limits

- The shared core has no Android, Qt, HTTP or USB types.
- Android CMake adds the core and SDR targets and links the JNI shared library to openadsb_core and openadsb_rtl_tcp_device.
- The current decoder is partial. DF18, complete Mode S coverage, robust timing/frequency recovery and broader message support are not implemented.
- rtl_tcp has no reliable overrun telemetry; the adapter reports overrun state as unknown.
- The Android service owns the native session handle and serializes JNI lifecycle calls. Native stop requests cancellation and joins its worker before destroy.
- Direct Android USB Host, USB file descriptor adoption and physical RTL-SDR operation are not implemented or verified.

## Verification snapshot

The Windows Release CMake build and CTest passed (3/3 tests). The public raw-IQ fixture replay produced 142 CRC-valid DF17 messages and one tracked aircraft. Android NDK targets built for arm64-v8a, armeabi-v7a, x86 and x86_64; APK build passed and Android instrumentation passed 8/8 on an Android 17 emulator. No physical SDR or handset was verified. The available local IQ capture replay yielded zero CRC-valid DF17 frames.

## Security and licensing

The project remains MIT licensed. The public raw-IQ fixture retains its BSD-3-Clause notice. No GPL/AGPL library, proprietary SDK or SDR binary is bundled. An externally installed rtl_tcp server uses plain TCP without built-in authentication or encryption; use only a trusted, restricted network.

Any future HTTP/WebSocket server must bind to loopback by default. LAN binding requires an explicit user setting and documented security controls. Do not configure router port forwarding or internet exposure by default.

## Target layout

    app/                         Android Kotlin/Compose + JNI
    core/include/openadsb/       portable station, DF17, CPR, tracker and IQ APIs
    core/src/                    shared C++17 implementation
    sdr/include/openadsb/sdr/    portable SDR contract
    sdr/src/                     external rtl_tcp client/device adapter
    desktop/qt/                  optional Qt 6 shell; no live SDR integration
    services/                    planned application and network services
    web/                         planned browser client
    tests/core/                  C++ core, rtl_tcp loopback and fixture tests
    docs/                        API, USB, architecture and platform decisions

For stage-level implementation evidence, see ETAPA_2_4_REPORT.md and the current TEST_RESULTS.md.
