# SDR support status

## Supported transport path

The application can configure an external rtl_tcp TCP endpoint. Android's receiver service passes the stream to the project-authored C++ RtlTcpDevice adapter and shared receiver core. The endpoint defaults to 127.0.0.1:1234; on Android, loopback is the Android device itself. A separate rtl_tcp server must be installed and started by the user. No executable, DLL or SDR library is bundled.

The adapter and receiver lifecycle have Windows loopback fake-server tests. Android NDK builds the adapter and JNI library, and the Android foreground service/UI was exercised against an unavailable localhost endpoint on an emulator. That check observed the expected reconnect/error state and zero IQ counters; it did not verify a live stream or physical SDR.

| Capability | Windows | Linux | macOS | Android |
|---|---|---|---|---|
| Shared C++ core | BUILD VERIFIED, TESTED | NOT RUN | NOT RUN | BUILD VERIFIED |
| External rtl_tcp adapter | BUILD VERIFIED, TESTED with loopback fake server | NOT RUN | NOT RUN | BUILD VERIFIED; emulator runtime path entered reconnecting with no server |
| Android receiver service/JNI | N/A | N/A | N/A | BUILD VERIFIED, TESTED on Android 17 emulator |
| Physical RTL-SDR hardware | NOT RUN | NOT RUN | NOT RUN | NOT RUN |
| Direct USB SDR | PLANNED | PLANNED | PLANNED | PLANNED |

## Device families

No family below has a direct USB driver/backend in this release. A device may be used only if a separately installed rtl_tcp server can serve its IQ stream; that route has not been hardware-verified here.

| Device family | Status | Notes |
|---|---|---|
| RTL-SDR Blog V3/V4/V4L Lite | NOT RUN | Physical V4/R828D reception is not verified by this alpha; no direct USB backend |
| Airspy | PLANNED | No backend selected or built |
| SDRplay | PLANNED | Proprietary SDK not included; terms and redistribution require review |
| HackRF | PLANNED | No backend selected or built |
| SoapySDR | PLANNED | Any selected module and transitive licenses need review |
| LimeSDR / USRP | PLANNED | No backend selected or built |

## Safety and license limits

The rtl_tcp transport is plain TCP without built-in authentication or encryption. Do not expose it to untrusted or public networks. The project does not bundle the service and makes no legal conclusion about the separately obtained server's license. The main project remains MIT licensed; the included IQ fixture keeps its BSD-3-Clause notice. See LICENSES.md, SDR_LICENSE_AUDIT.md and USB_DESIGN.md.
