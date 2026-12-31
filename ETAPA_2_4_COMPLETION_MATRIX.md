# Etapa 2.4 Completion Matrix

| ID | Area | Requirement / evidence | Status |
|---|---|---|---|
| CORE-001 | Shared core | Bounded recent-first aircraft summaries; no history copied into UI snapshot | IMPLEMENTED |
| CORE-002 | Tracker | Stale aircraft expiry (60 s) and count/rows use the same snapshot path | TESTED |
| JNI-001 | Native bridge | Bounded aircraft row array, field validation and invalid handle behavior | TESTED |
| JNI-002 | Android linkage | Android CMake includes shared core and links the SDR device target | BUILD VERIFIED |
| AND-001 | APK | Debug APK built and contains JNI library for four ABIs | BUILD VERIFIED |
| AND-002 | Receiver UI | Actual tracked-aircraft list/detail model; empty state shown when no records exist | TESTED |
| AND-003 | Map UI | Provider absence is explicit; only valid decoded coordinates can be shown | TESTED |
| AND-004 | Demo separation | Demo information is separately labelled and does not populate receiver records | TESTED |
| AND-005 | FGS lifecycle | Emulator notification prompt, foreground connectedDevice service, Start/Stop repeated | TESTED |
| AND-006 | Notification permission | Prompt observed and final installed package reports granted=true | TESTED |
| AND-007 | Live status | No LIVE state shown when rtl_tcp at localhost is unavailable and IQ counters are zero | TESTED |
| SDR-001 | Network SDR | UI uses an external rtl_tcp endpoint, defaulting to loopback | IMPLEMENTED |
| SDR-002 | Android external source | No rtl_tcp server was connected; live IQ flow through Android was not exercised | NOT RUN |
| SDR-003 | Direct USB | No Android direct USB backend is implemented or claimed | PLANNED |
| ADSB-001 | Fixture | Public raw-IQ replay: 356868 samples, 728 preambles, 207 candidates, 142 valid DF17, 142 decoded, 1 aircraft | TESTED |
| ADSB-002 | Local capture | Replay of 19,931,136-byte capture: 9,965,568 samples and 0 valid DF17 | TESTED |
| LIFE-001 | Native lifecycle | Loopback tests cover disconnect/reconnect, stop during connect/backoff and pending-read cancellation | TESTED |
| WIN-001 | Windows build | Visual Studio Release CMake configure and build exit 0 | BUILD VERIFIED |
| WIN-002 | Windows tests | CTest 3/3 passed | TESTED |
| AND-BUILD-001 | NDK build | Gradle externalNativeBuildDebug completed for four ABIs | BUILD VERIFIED |
| AND-TEST-001 | Instrumentation | Android 17 API 37 AVD: 8/8 tests passed | TESTED |
| AND-TEST-002 | JVM unit tests | Gradle task reports NO-SOURCE | NOT RUN |
| AND-TEST-003 | Lint | 6 warnings, 0 errors; lintDebug completed | TESTED |
| HW-001 | Physical Android | No physical Android device attached; AVD is not a handset | NOT RUN |
| HW-002 | RTL-SDR | No physical RTL-SDR / live rtl_tcp session tested in this stage | NOT RUN |
| LIC-001 | Licensing | `scripts/check-licenses.sh` exit 0; MIT and BSD-3-Clause fixture notices verified | TESTED |
| SAFE-001 | Whitespace | `git diff --check` exit 0 (Git printed line-ending conversion advisories) | TESTED |
| GIT-001 | Repository safety | Branch develop, HEAD bdc2133; no commit or push | TESTED |

## Interpretation

`IMPLEMENTED` means code is present. `BUILD VERIFIED` means the named build completed. `TESTED` refers only to the named test or emulator behavior. `NOT RUN` means no result was obtained. No item is marked `HARDWARE VERIFIED`: emulator and offline IQ replay do not establish physical SDR operation.
