# SDR backend report

## Implemented transport

The portable ISdrBackend / ISdrDevice contract is implemented with explicit configuration, lifecycle, bounded sample reads, timestamps, error results and tri-state overrun metadata. RtlTcpDevice adapts a separately running rtl_tcp TCP service to that contract and the shared C++ receiver pipeline.

The Android JNI shared library links the same openadsb_core target as the standalone CMake build and also links openadsb_rtl_tcp_device. ReceiverService owns the native session handle and runs receiver work away from the UI thread. The Android UI shows connection errors and only marks LIVE after recent real IQ samples.

## Verification

- Windows Release core/adapter build: BUILD VERIFIED.
- Windows CTest: TESTED, 3/3 CTest tests passed. Loopback fake-server tests include fragmented streams, invalid headers, disconnect/reconnect, stop during connect/backoff and cancellation of pending reads.
- Android native build: BUILD VERIFIED for arm64-v8a, armeabi-v7a, x86 and x86_64.
- Android APK and instrumentation: BUILD VERIFIED and TESTED, 8/8 instrumentation tests on an Android 17 emulator.
- Emulator service test: foreground connectedDevice start/stop and unavailable rtl_tcp error/reconnect path observed. No server supplied IQ, so no live ADS-B data was decoded.
- Physical RTL-SDR and physical Android handset: NOT RUN.
- Linux/macOS adapter and Qt integration: NOT RUN.

## Device and license boundary

RtlTcpDevice is a network transport adapter, not direct USB support. No RTL-SDR driver, GPL/AGPL library, proprietary SDK, DLL or rtl_tcp executable is bundled. Android USB permission, UsbDeviceConnection descriptor ownership and detach/reconnect support remain unimplemented. See SDR_LICENSE_AUDIT.md, RTL_TCP_PROTOCOL_NOTES.md and USB_DESIGN.md.

The MIT project license is unchanged. The public IQ fixture retains its BSD-3-Clause notice.
