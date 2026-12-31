# Multiplatform readiness report — v0.1.0-alpha.1

## Current release status

The repository has a tested shared C++17 core and an Android app connected to it through JNI. It is an early alpha, not a complete application for every target platform.

| Platform / component | Current status | Evidence / limits |
|---|---|---|
| Shared C++ core on Windows | BUILD VERIFIED, TESTED | Release CMake build and CTest passed 3/3 |
| Shared C++ core in Android NDK | BUILD VERIFIED | Same core CMake target included in Android build for four ABIs |
| Android app | BUILD VERIFIED, TESTED | Debug APK built; 8/8 instrumentation tests on Android 17 emulator |
| Android rtl_tcp runtime | TESTED on emulator error path | Foreground service starts/stops; no server available, so reconnect/error and zero IQ counts, not LIVE |
| Windows Qt desktop | NOT RUN | Qt shell source exists but has not been built or connected to live receiver |
| Linux desktop/core | NOT RUN | No local Linux build |
| macOS desktop/core | NOT RUN | No local macOS build |
| Web interface/admin service | PLANNED | No backend service or browser client is release-ready |
| Physical SDR / handset | NOT RUN | No physical hardware test in this release |

## Implemented scope

- C++17 station validation, partial CRC-checked DF17 parsing, selected fields, airborne/reference-based surface CPR, tracking and streaming unsigned 8-bit I/Q demodulation.
- External rtl_tcp network adapter; no direct USB SDR backend and no bundled rtl_tcp executable.
- Android foreground receiver service, JNI snapshots/counters and actual decoded-aircraft list/detail data path.
- Explicit empty states for no aircraft and no configured map provider.
- Public IQ fixture regression with preserved BSD-3-Clause notice.

The public fixture replay produced 142 CRC-valid DF17 frames and one tracked aircraft. The available local live-IQ capture replay produced zero CRC-valid DF17 frames. Neither result is proof of a current live RTL-SDR connection.

## Remaining platform work

Android USB permission/descriptor lifecycle, physical phone and SDR testing, wider Mode S coverage, map provider, Qt live-receiver integration, Linux/macOS builds, web services and output formats remain incomplete or unverified. See ETAPA_2_4_REMAINING_WORK.md and ROADMAP.md.
