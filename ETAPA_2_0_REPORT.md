# ETAPA 2.0 - Multiplatform completion status

**Overall status: INCOMPLETE.** This pass implemented and verified one concrete shared-core path: a C++ rtl_tcp adapter behind the existing ISdrDevice contract. Android, Qt UI, web, persistence, network outputs, direct USB backends, distribution packages and complete ADS-B coverage remain unfinished.

## Repository state

- Branch: develop
- HEAD at audit start: bdc2133 (same commit as origin/develop)
- Working tree at audit start: clean
- No branch switch, commit, push, dependency installation or license acceptance was performed.

## Implemented in this pass

- Added RtlTcpDevice, an ISdrDevice adapter for an independently run rtl_tcp server. Default endpoint is 127.0.0.1:1234.
- Added bounded U8 IQ reads (up to 64 KiB), 100 ms read timeout, frequency/sample-rate/gain/AGC command mapping, monotonic receive timestamps, stop cancellation, error state and reconnect after normal stop. A follow-up regression now also covers reconnect after a remote disconnect.
- Registered the adapter in CMake and added loopback regression tests for lifecycle, reconnect, cancellation, U8 conversion and forwarding a CRC-valid synthetic DF17 into ReceiverPipeline.
- Updated current SDR, architecture, build and test status documentation to distinguish this transport adapter from direct USB or hardware support.

## Verified results

- Windows Release CMake configuration and C++ build: BUILD VERIFIED.
- CTest: 3/3 tests passed. This includes core tests, rtl_tcp protocol/adapter tests and the public IQ fixture replay.
- Fixture replay: 356,868 samples, 728 preamble candidates, 207 candidate frames, 142 CRC-valid DF17 frames, 142 decoded messages and 1 tracked aircraft.
- Supplied live capture replay: 9,965,568 samples, 145,591 preamble candidates, 79,635 candidate frames, 0 CRC-valid DF17 frames, 0 decoded messages and 0 tracked aircraft.
- The live IQ result does not justify changing DSP or CRC thresholds.

Exact build commands, environment and exit results are in ETAPA_2_0_BUILD_VERIFICATION.md.

## Not completed

- No direct RTL-SDR USB backend or Android USB descriptor ownership.
- No application worker/service integration for the new device; no UI starts it.
- No live Android or Qt map, aircraft list/detail flow, station receiver management or production desktop app.
- No REST, WebSocket, Beast, SBS1, JSON network service, SQLite history service or authentication.
- No Windows/Linux/macOS installable distribution.
- No local Linux/macOS build, Android Gradle build, Qt build or Android device test.
- No hardware session was run in this pass. Historical user-reported rtl_test/rtl_adsb results remain separate from this pass.

The complete requirement-by-requirement status is in ETAPA_2_0_COMPLETION_MATRIX.md. The stage must remain open.

## Follow-up verification

After adding error-state reconnect and its loopback regression, the Windows Release build was rerun (exit 0) and CTest was rerun (exit 0, 3/3 tests passed, 4.55 seconds (final rerun)). The fixture remained at 142 CRC-valid DF17 frames and one tracked aircraft. See the completion matrix and remaining-work report for all stage requirements.
