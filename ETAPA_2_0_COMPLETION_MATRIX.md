# Etapa 2.0 – Completion matrix

Scope: master requirements A–Q. Status describes evidence in the repository after this work, not planned intent. `IMPLEMENTED` means source exists; `BUILD VERIFIED` and `TESTED` require the actual local C++ run listed in `ETAPA_2_0_BUILD_VERIFICATION.md`. No Android, Qt, hosted CI, Linux/macOS, or physical SDR run is implied.

| ID | Requirement | Before / this-stage evidence and remaining blocker | Status |
|---|---|---|---|
| A-01 | Inspect repository, modules, sources, tests, workflows, docs, Git history and current develop state | Targeted inventory and key-path review; not every source/document read line by line. `git log` and status recorded in stage report. | NOT RUN |
| A-02 | Identify implementations, TODO/stubs, dependencies, licenses and documentation mismatches | Inspected Android/Qt/services/web/CMake/workflow and key docs. Exhaustive whole-repo scan and independent audit remain. | NOT RUN |
| B-01 | Determine actual RTL-SDR sampling, 1090 MHz, sample rate, gain, AGC and RF behavior | Adapter maps requested 1090 MHz/2 MS/s/gain/AGC commands; no live rtl_tcp server or RF run. | IMPLEMENTED |
| B-02 | Correct IQ sampling, buffering, preamble, PPM and frame extraction | Existing core replay path retained; adapter uses bounded U8 IQ reads and converts interleaved I/Q. Fixture replay passed. | TESTED |
| B-03 | DF recognition, parity/CRC and supported DF17 | Existing core and synthetic adapter-to-core frame test; known fixture gave 142 CRC-valid DF17. No CRC weakening. | TESTED |
| B-04 | ICAO, callsign, altitude and velocity | Existing partial decoder; fixture and prior unit coverage. Full field coverage and independent live-data validation remain. | TESTED |
| B-05 | Airborne/surface CPR and position | Existing partial core coverage; no new CPR implementation in this stage. | TESTED |
| B-06 | Aircraft tracking and time updates | Existing bounded tracker; fixture result tracked one aircraft. Production live timing not verified. | TESTED |
| B-07 | Corrupt frames, noise, loss, split blocks, multiple messages and invalid CRC | Existing C++ unit/protocol cases ran; exhaustive RF noise/loss matrices not run. | TESTED |
| B-08 | Compare real-data decode with an independent decoder | Current capture replay remains zero valid DF17; no independent decoder comparison performed. | NOT RUN |
| B-09 | Receiver restart, USB disconnect and long-duration behavior | Loopback disconnect recovery and start/stop tested; physical USB detach and soak test unavailable. | TESTED |
| C-01 | Real Android live map and map background | Android remains demo; no map provider or live position source. | PLANNED |
| C-02 | Live aircraft list and aircraft detail fields | No live Android aircraft flow. | PLANNED |
| C-03 | Automatic position updates without screen refresh | No live Android receiver state stream. | PLANNED |
| C-04 | Station configuration and location management | Existing manual station persistence is separate from live receiver work; no new implementation here. | IMPLEMENTED |
| C-05 | Android USB Host, supported SDR connection and permissions | No USB device enumeration/FD transfer or SDR driver. | BLOCKED |
| C-06 | Foreground service and correct background lifecycle | `ReceiverService` remains placeholder; no receiver worker integration. | PLANNED |
| C-07 | START/STOP, connection state, errors and diagnostics | No live Android receiver controls. | PLANNED |
| C-08 | Navigation, permissions and responsive phone UI | Existing demo UI only; full product behavior not verified. | PLANNED |
| C-09 | Do not present demo data as live | Existing UI labels demo/non-live states; no fake live aircraft introduced. | IMPLEMENTED |
| D-01 | Windows Qt SDR discovery and configuration | Qt shell has no linked live `RtlTcpDevice` UI path. | PLANNED |
| D-02 | Windows geographic map, aircraft list and detail | Qt source has a coordinate plot and capture-file replay; no basemap or live receiver. | IMPLEMENTED |
| D-03 | Windows receiver state and START/STOP | No live receiver controls. | PLANNED |
| D-04 | Windows station settings and diagnostics | Source-only station form/diagnostics; Qt not built. | IMPLEMENTED |
| D-05 | Windows output configuration and persistence | Not implemented. | PLANNED |
| D-06 | Windows stable installable distribution | No package produced. | NOT RUN |
| E-01 | Linux desktop product functions | Qt source shell only; no product receiver integration. | PLANNED |
| E-02 | Linux udev permissions and dependency installation | No udev rules or tested installation procedure. | NOT RUN |
| E-03 | Linux SDR access | No local Linux build or hardware. | NOT RUN |
| E-04 | Linux distribution and supported distro compatibility | No package or distro matrix run. | NOT RUN |
| F-01 | macOS desktop product functions | Qt source shell only. | PLANNED |
| F-02 | Apple Silicon and Intel builds | No macOS runner used. | NOT RUN |
| F-03 | macOS USB/SDR access and distribution | No backend or hardware run. | NOT RUN |
| F-04 | macOS signing/notarization requirements | Not investigated for a concrete app package. | NOT RUN |
| G-01 | Portable SDR contract and backend boundaries | `ISdrDevice` exists; new `RtlTcpDevice` adapts an independently running TCP service. | IMPLEMENTED |
| G-02 | RTL-SDR V3/V4 support | rtl_tcp transport can speak to a compatible service; no direct driver and no V4/V4L hardware verification. | BLOCKED |
| G-03 | SDRplay family | No SDK/backend; proprietary terms not adopted. | PLANNED |
| G-04 | Airspy family | No SDK/backend selected. | PLANNED |
| G-05 | HackRF | No backend selected. | PLANNED |
| G-06 | SoapySDR and module licensing | No dependency or module selected; module-level license review remains. | PLANNED |
| G-07 | LimeSDR | No SDK/backend selected. | PLANNED |
| G-08 | USRP | No SDK/backend selected. | PLANNED |
| H-01 | REST API | No HTTP service. | PLANNED |
| H-02 | WebSocket live updates | No WebSocket service. | PLANNED |
| H-03 | Web receiver status and aircraft list | No web backend/frontend. | PLANNED |
| H-04 | Web station and SDR configuration | No web controls. | PLANNED |
| H-05 | Web output configuration | No network-output service. | PLANNED |
| H-06 | Web diagnostics and logs | No web diagnostics service. | PLANNED |
| H-07 | Localhost as default bind address | No web listener exists. | PLANNED |
| H-08 | Secure access authentication | No service/auth implementation. | BLOCKED |
| H-09 | LAN access only by explicit opt-in | No listener configuration exists. | PLANNED |
| I-01 | SQLite station configuration | Android manual station persistence exists; no shared service DB. | IMPLEMENTED |
| I-02 | Persist receiver settings | No shared receiver settings persistence. | PLANNED |
| I-03 | Aircraft history and retention policy | No aircraft-history DB. | PLANNED |
| I-04 | Persist application state | No cross-platform state store. | PLANNED |
| I-05 | Beast TCP 30005 output | Not implemented. | PLANNED |
| I-06 | SBS1/BaseStation TCP 30003 output | Not implemented. | PLANNED |
| I-07 | JSON API/output | Not implemented. | PLANNED |
| I-08 | Reconnect and network error handling | Adapter reconnect after server disconnect is covered by loopback regression; protocol outputs remain absent. | TESTED |
| I-09 | FR24/ADS-B Exchange through documented authorized paths | No external feeder integration or undocumented protocol added. | BLOCKED |
| J-01 | Portable C++17 ADS-B core | Windows Release core compiled. | BUILD VERIFIED |
| J-02 | Clear platform module boundaries | Core, SDR contract and adapter remain separate CMake targets; application integration is incomplete. | IMPLEMENTED |
| J-03 | Shared decoded aircraft models | Existing C++ core models used by the adapter test path. | IMPLEMENTED |
| J-04 | Safe cross-thread data handoff | Adapter serializes device I/O and cancellation; no app-level event stream. | TESTED |
| J-05 | Bound CPU and memory | IQ read cap 64 KiB, 100 ms read timeout; broader end-to-end budgets not measured. | IMPLEMENTED |
| J-06 | Correct SDR lifecycle | Open/configure/start/read/stop/close and cancellation loopback cases ran. | TESTED |
| J-07 | Recover after disconnect | Error-state restart reconnects and reapplies config; loopback regression passed. | TESTED |
| K-01 | C++ unit tests | CTest core tests passed. | TESTED |
| K-02 | Integration tests | rtl_tcp adapter-to-core integration test passed. | TESTED |
| K-03 | IQ replay tests | BSD fixture and live capture replay executed. | TESTED |
| K-04 | Network protocol tests | Fake loopback rtl_tcp tests passed; no production server session. | TESTED |
| K-05 | Android JVM tests | No Gradle/Wrapper available. | NOT RUN |
| K-06 | Android instrumentation | No test device attached in this pass. | NOT RUN |
| K-07 | Qt build/tests | Qt 6 absent locally. | NOT RUN |
| K-08 | Windows build/tests | Release build and CTest 3/3 passed. | TESTED |
| K-09 | Linux build/tests | Not run locally; hosted workflow not triggered. | NOT RUN |
| K-10 | macOS build/tests | Not run locally; hosted workflow not triggered. | NOT RUN |
| K-11 | License verification | Exact `scripts/check-licenses.sh` completed exit 0. | TESTED |
| K-12 | Security review | Local-only default, bounded reads; rtl_tcp itself has no auth/encryption, and app controls are absent. | IMPLEMENTED |
| K-13 | Physical RTL-SDR hardware test | No rtl_tcp listener or receiver process available during this pass. | NOT RUN |
| L-01 | Android APK artifact | Build not run. | NOT RUN |
| L-02 | Windows installer | Not produced. | PLANNED |
| L-03 | Linux package | Not produced. | PLANNED |
| L-04 | macOS app artifact | Not produced. | PLANNED |
| L-05 | Platform installation guides | Existing docs cover parts; complete tested distribution guides remain. | PLANNED |
| M-01 | Preserve MIT project license | No license files changed; check-licenses passed. | TESTED |
| M-02 | No unapproved GPL/proprietary SDK | No dependency or SDK added; rtl_tcp is an external process and not bundled. | TESTED |
| M-03 | Protect station and receiver privacy | No web/remote services added; capture data preserved. | IMPLEMENTED |
| M-04 | Secure network services | Only localhost-default rtl_tcp client; external rtl_tcp is unauthenticated/unencrypted. | BLOCKED |
| N-01 | Unique IDs for all master requirements | This matrix assigns IDs A-01 through Q-01; grouped rows are described explicitly. | IMPLEMENTED |
| N-02 | Record before-stage state | Each row records baseline/evidence succinctly; detailed baseline in stage report. | IMPLEMENTED |
| N-03 | Link work to files | Evidence and implementation paths are cited in reports and source. | IMPLEMENTED |
| N-04 | Attach test evidence | Exact command and result records in build verification. | IMPLEMENTED |
| N-05 | Assign result/status | Each requirement row has a permitted status label. | IMPLEMENTED |
| N-06 | Record blockers | Missing tools, UI/backend work, hardware and platform limits are listed. | IMPLEMENTED |
| N-07 | Independent second pass | Targeted source/diff/docs consistency review performed; exhaustive all-files audit remains. | NOT RUN |
| N-08 | Do not omit any master section | Sections A–Q are represented. | IMPLEMENTED |
| O-01 | Six required Etapa 2.0 reports | Report, matrix, build, hardware, security/license and remaining-work documents are created. | IMPLEMENTED |
| P-01 | Preserve work, avoid destructive actions, installs, license acceptance, commit and push | No branch change, destructive Git command, dependency install, license acceptance, commit or push occurred. | IMPLEMENTED |
| Q-01 | Continue independent work until tools/time block completion | Added and verified a real adapter recovery fix; platform/product scope remains far beyond this local pass. | IMPLEMENTED |

## Independent second-pass conclusion

The matrix includes each master section and the implementation is deliberately narrow: external rtl_tcp adapter plus recovery, tested on Windows loopback. Stage 2.0 is **incomplete**. The highest-risk open items are live hardware reception/decode evidence, Android USB/service/map integration, and actual product UI/service/network features.