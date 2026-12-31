# SDR compatibility matrix

Statuses describe only this release's source/build/test evidence. A compiled adapter is not proof that a named radio works.

| Capability / device | Windows | Linux | macOS | Android | Evidence / limit |
|---|---|---|---|---|---|
| Shared C++17 core | BUILD VERIFIED, TESTED | NOT RUN | NOT RUN | BUILD VERIFIED | Windows Release CMake/CTest; Android NDK build |
| External rtl_tcp transport | BUILD VERIFIED, TESTED | NOT RUN | NOT RUN | BUILD VERIFIED, TESTED on emulator error path | Windows loopback fake server; Android JNI/service enters reconnect with no server |
| RTL-SDR Blog V3/V4/V4L Lite hardware | NOT RUN | NOT RUN | NOT RUN | NOT RUN | No physical RTL-SDR test in this release |
| Direct RTL-SDR USB | PLANNED | PLANNED | PLANNED | PLANNED | No direct USB driver/backend |
| Airspy | PLANNED | PLANNED | PLANNED | PLANNED | No backend or SDK selected |
| SDRplay | PLANNED | PLANNED | PLANNED | PLANNED | Proprietary SDK not included; license/redistribution review required |
| HackRF | PLANNED | PLANNED | PLANNED | PLANNED | No backend selected |
| SoapySDR | PLANNED | PLANNED | PLANNED | PLANNED | Module-specific and transitive licenses need review |
| LimeSDR / USRP | PLANNED | PLANNED | PLANNED | PLANNED | No backend selected |

The Android app can connect only through the configured network rtl_tcp endpoint. 127.0.0.1 refers to the Android device. The service is not bundled, and the project makes no legal conclusion about its separately obtained license. rtl_tcp is unauthenticated, unencrypted TCP; use a trusted, restricted network.

The Android app's receiver path is not a direct USB implementation. The Android NDK build compiles the shared core, rtl_tcp adapter and JNI library, but a build does not verify physical SDR operation. No hardware status is marked HARDWARE VERIFIED.

The project remains MIT licensed. The public IQ fixture's BSD-3-Clause notice is preserved in tests/core/fixtures/NOTICE.md and verified by scripts/check-licenses.sh.
