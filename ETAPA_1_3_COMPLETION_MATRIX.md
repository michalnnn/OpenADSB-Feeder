# Etapa 1.3 — Completion matrix

Each row maps directly to one A–O checklist ID. `IMPLEMENTED` records present source/configuration, not build or runtime proof. Incomplete checklist items are reported as `PLANNED`; their evidence and blocker remain visible.

| ID | Requirement | Status | Evidence and remaining blocker |
|---|---|---|---|
| A01 | Audit C++ core, datových modelů a duplicit | PLANNED | `core/**`; Projít API/implementace/diff a opravit regresně testovatelnou chybu; blocker: C++ build zatím nedostupný |
| A02 | Audit Android UI a životního cyklu | IMPLEMENTED | `app/src/main/java/org/openadsb/feeder/MainActivity.kt`, `ReceiverService.kt`, `StationLocationRepository.kt`, Android tests; UI/database/JNI call-path reviewed; Android build and instrumentation not run; blocker: JDK/SDK/Gradle/ADB unavailable |
| A03 | Audit JNI ownership a error handling | IMPLEMENTED | `app/src/main/cpp/native_bridge.cpp`, `NativeBridge.kt`, JNI tests; Current JNI is stateless and owns no FD/buffer; negative/valid station assertions exist but native build/test not run; blocker: CMake/NDK/JDK unavailable |
| A04 | Audit receiver pipeline | IMPLEMENTED | `core/src/receiver_pipeline.cpp`, `core/include/openadsb/receiver_pipeline.hpp`; Projektové testy bloků, chyb a tracker handoff; blocker: Testy nelze spustit |
| A05 | Audit IQ demodulatoru | IMPLEMENTED | `core/src/iq_demodulator.cpp`, `core/include/openadsb/iq_demodulator.hpp`; Syntetické bloky + reálné fixture v CTest; blocker: CMake/MSVC/CTest chybí |
| A06 | Audit DF17/Mode S dekodéru | IMPLEMENTED | `core/src/modes.cpp`, `core/include/openadsb/modes.hpp`; Nezávislé vektory a CRC testy; blocker: Build/test blokován |
| A07 | Audit CPR, souřadnic a časů | IMPLEMENTED | `core/src/cpr.cpp`, `core/include/openadsb/cpr.hpp`; Publikovaný even/odd vektor, stale/reversed páry; blocker: Build/test blokován |
| A08 | Audit aircraft trackeru, paměťových limitů a thread contractu | IMPLEMENTED | `core/src/aircraft_tracker.cpp`, `core/include/openadsb/aircraft_tracker.hpp`; Životní cyklus, stale expiry, limity, caller synchronization; blocker: Build/test blokován |
| A09 | Audit SQLite repository | IMPLEMENTED | `app/src/main/java/org/openadsb/feeder/StationLocationRepository.kt`, Android repository tests; Input, confirmation, transaction and load paths reviewed; instrumentation source exists; blocker: Android toolchain/device unavailable |
| A10 | Audit Qt shell a capture replay | IMPLEMENTED | `desktop/qt/**`; Qt configure/build a UI smoke test; blocker: Qt 6/CMake/compiler chybí |
| A11 | Audit CMake platform targets | PLANNED | `CMakeLists.txt`, `core/CMakeLists.txt`, `sdr/CMakeLists.txt`, `desktop/qt/CMakeLists.txt`, `app/src/main/cpp/CMakeLists.txt`; Configure/build na Windows/Linux/macOS; blocker: Windows toolchain chybí; CI zatím jen lokální změna |
| A12 | Audit GitHub Actions a reportů | PLANNED | `.github/workflows/android.yml`, `TEST_RESULTS.md`; Workflow diff, remote refs; skutečné CI až po publikaci; blocker: GitHub CLI chybí; nesmí se pushovat |
| A13 | Audit dokumentace a licencí | IMPLEMENTED | `LICENSE`, `LICENSES.md`, `tests/core/fixtures/**`, docs; MIT diff, fixture SHA-256 and full BSD notice inspected; blocker: No new runtime license selected |
| A14 | Audit bezpečnosti, času a přenositelnosti | PLANNED | `core/**`, `app/**`, `desktop/**`, `scripts/**`; Known key/token and binary scans; code review; platform builds remain necessary; blocker: Target toolchains unavailable; no maintained secret scanner approved |
| B01 | Ubuntu/Windows/macOS C++17 matice | IMPLEMENTED | `.github/workflows/android.yml`; Ověřit YAML/diff; remote run na třech OS; blocker: Matice není v `HEAD`/remote refs; bez push/PR |
| B02 | CMake konfigurace na všech třech OS | IMPLEMENTED | `.github/workflows/android.yml`, `CMakeLists.txt`; CMake configure v CI; blocker: Remote job zatím neexistuje |
| B03 | CTest v CI | IMPLEMENTED | `.github/workflows/android.yml`, `core/CMakeLists.txt`; CTest verbose output; blocker: Remote job zatím neexistuje |
| B04 | Reálný IQ fixture test | IMPLEMENTED | `tests/core/station_location_tests.cpp`, `tests/core/fixtures/**`; Skutečný OpenADSB `ReceiverPipeline` test; blocker: Lokální C++ toolchain chybí |
| B05 | Syntetické IQ/protokolové testy oddělené od fixture | IMPLEMENTED | `tests/core/station_location_tests.cpp`, `tests/core/README.md`; CTest assertions a oddělené výstupy; blocker: Testy neběžely |
| B06 | Qt desktop build v CI při bezpečné dostupnosti Qt | BLOCKED | `desktop/qt/CMakeLists.txt`, workflow; Qt 6 build; blocker: Qt instalace/redistribuční podmínky nejsou schválené; bez závislosti nepřidávat |
| B07 | Android Gradle build | IMPLEMENTED | `.github/workflows/android.yml`, `app/build.gradle.kts`; `assembleDebug` v CI; blocker: SDK licence musejí být předem přijaté správcem; remote běh není dostupný |
| B08 | Android JNI build | IMPLEMENTED | `.github/workflows/android.yml`, `app/src/main/cpp/CMakeLists.txt`; `:app:externalNativeBuildDebug`; blocker: Android SDK/NDK/Gradle remote run není ověřen |
| B09 | Kontrola licencí | IMPLEMENTED | `scripts/check-licenses.sh`, `.github/workflows/android.yml`, license/fixture files; PowerShell verified MIT/BSD notice clauses and fixture SHA-256; CI script source is prepared but Git Bash startup is blocked locally; blocker: Remote CI requires publishing the workflow change |
| B10 | Kontrola tajných údajů | BLOCKED | repository content scan only; Existing workspace scan found no known key/token patterns; no CI scanner added; blocker: A maintained scanner would add a third-party tool/action without approval; simple regex is not a reliable substitute |
| B11 | Formát/whitespace kontrola | IMPLEMENTED | `.github/workflows/android.yml`, `git diff --check`; Local diff check; CI compares event base to current SHA; blocker: Workflow change is not published |
| B12 | Upload test reportů a relevantních build artefaktů | IMPLEMENTED | `.github/workflows/android.yml`; CTest JUnit XML and Android APK upload steps; remote artifact existence pending; blocker: Hosted CI has not run the local workflow |
| C01 | Přesný inventory VS/MSVC/SDK/CMake/CTest/Ninja/Qt/JDK/Android/Gradle | IMPLEMENTED | `ETAPA_1_2_REPORT.md`, tento checklist; `vswhere`, registry/path/Get-Command; blocker: Chybějící komponenty nelze instalovat bez souhlasu |
| C02 | `WINDOWS_BUILD.md` s jednoduchým postupem | IMPLEMENTED | `WINDOWS_BUILD.md`; Projít na clean Windows install; blocker: Žádný MSVC/SDK/CMake k ověření |
| C03 | Bezpečný PowerShell toolchain check | TESTED | `scripts/windows/check-toolchain.ps1`; Skript spuštěn; přesně vypsal chybějící toolchain a vrátil exit code 1; blocker: C++ toolchain chybí; test záměrně skončil BLOCKED |
| C04 | Bezpečný CMake configure script | IMPLEMENTED | `scripts/windows/configure-core.ps1`; PowerShell parser + chybějící-CMake guard; blocker: CMake chybí |
| C05 | Bezpečný C++ build script | IMPLEMENTED | `scripts/windows/build-core.ps1`; PowerShell parser + nezkonfigurovaný-build guard; blocker: MSVC/build chybí |
| C06 | Bezpečný CTest script | IMPLEMENTED | `scripts/windows/test-core.ps1`; PowerShell parser + chybějící CTest konfigurace; blocker: CTest chybí |
| C07 | Qt build script bez instalace/licence | IMPLEMENTED | `scripts/windows/build-qt.ps1`; PowerShell parser + missing Qt guard; blocker: Qt chybí |
| D01 | DF17 CRC a identifikace | IMPLEMENTED | `core/src/modes.cpp`, tests; Nezávislý KLM1023 vektor; blocker: Build/test blokován |
| D02 | Další Mode S DF typy | PLANNED | `core/src/modes.cpp`, model/tests; Referenční Mode S vektory; blocker: Potřebuje návrh modelu a testování |
| D03 | Airborne position/altitude/CPR | IMPLEMENTED | `core/src/modes.cpp`, `core/src/cpr.cpp`, tests; Nezávislé parity/altitude/coordinate assertions; blocker: Build/test blokován |
| D04 | Surface position a CPR | IMPLEMENTED | `core/src/cpr.cpp`, `core/src/modes.cpp`, tracker/model/tests; Publikovaný even/odd pair, reference location, movement/track expectations; blocker: C++ tests not run; CMake/MSVC missing |
| D05 | Airborne velocity, heading, speed, vertical rate | IMPLEMENTED | `core/src/modes.cpp`, model/tracker/tests; Nezávislé TC19 subtypes 1/3 reference; source tests for 2/4 scale; blocker: C++ tests not run; CMake/MSVC missing |
| D06 | Emergency status a squawk | PLANNED | `core/src/modes.cpp`, model/tests; Nezávislé DF17 type-code reference; blocker: Nutná implementace a nezávislé vektory |
| D07 | Altitude/surveillance status a invalid values | PLANNED | `core/src/modes.cpp`, tests; Q/M bit boundary a parity/CRC testy; blocker: Build/test blokován |
| D08 | Rozlišení supported vs unsupported typů | PLANNED | `core/include/openadsb/modes.hpp`, model/tests; Table-driven testy všech rozmezí; blocker: API návrh |
| D09 | NIC/NAC/SIL quality metadata | PLANNED | `core/src/modes.cpp`, common model/tests; ADS-B field reference vektory; blocker: Nutná důvěryhodná reference |
| D10 | Stale data a validace polohových/rychlostních hodnot | PLANNED | CPR/tracker/model/tests; Časové hranice, rozsahy a invalid value testy; blocker: Build/test blokován |
| E01 | IQ sample conversion | IMPLEMENTED | `core/src/iq_demodulator.cpp`, tests; u8 I/Q a invalid byte testy; blocker: Testy neběžely |
| E02 | Buffer/chunk management a různé hranice | IMPLEMENTED | `core/src/iq_demodulator.cpp`, tests; Source regression loops every single-frame two-block split and tests two frames in one block; blocker: C++ tests not run |
| E03 | Preamble, PPM slicing a frame extraction | IMPLEMENTED | `core/src/iq_demodulator.cpp`, tests; Syntetické pulse vectors + fixture; blocker: Testy neběžely |
| E04 | CRC validation a tracker handoff | IMPLEMENTED | `core/src/receiver_pipeline.cpp`, tests; Valid/invalid CRC testy; blocker: Testy neběžely |
| E05 | Ztracené vzorky, nefinite samples, šum a poškozené rámce | IMPLEMENTED | IQ core/tests; Source checks discontinuity reset, NaN rejection, uniform background and CRC-invalid frame; blocker: C++ tests not run |
| E06 | Benchmarky | NOT RUN | —; Až po spolehlivém build/test toolchainu; blocker: Není ověřitelný běh |
| F01 | Zachovat `modes1.bin` BSD-3-Clause | IMPLEMENTED | `tests/core/fixtures/**`, `LICENSES.md`; SHA-256, license/notice text; blocker: Bez blokátoru |
| F02 | Test přes OpenADSB ReceiverPipeline | IMPLEMENTED | `tests/core/station_location_tests.cpp`; CTest skutečný běh; blocker: C++ toolchain chybí |
| F03 | Oddělit syntetické, reálné a analytické vstupy | IMPLEMENTED | `tests/core/README.md`, fixture; Source review; blocker: CTest neběžel |
| F04 | Zaznamenat bloky/vzorky/preambule/frame/CRC/messages/ICAO/aircraft | PLANNED | IQ statistics, tests, reports; CTest verbose výstup s reálnými hodnotami; blocker: Build/test blokován |
| G01 | Identifikace a callsign update podle ICAO | IMPLEMENTED | tracker/model/tests; Vektorové a lifecycle testy; blocker: Build/test blokován |
| G02 | Position/altitude update | IMPLEMENTED | tracker/model/tests; CPR reference test; blocker: Build/test blokován |
| G03 | Speed/course/vertical-rate update | IMPLEMENTED | `core/include/openadsb/aircraft_tracker.hpp`, `core/src/aircraft_tracker.cpp`, tests; Published velocity vectors in source; CTest pending; blocker: C++ test toolchain missing |
| G04 | Last received, data age, quality | PLANNED | tracker/model/tests; Monotonic time/stale/quality testy; blocker: Quality fields nejsou dekódovány |
| G05 | Stale expiry a memory bounds | IMPLEMENTED | tracker/tests; Stale a capacity testy; blocker: Build/test blokován |
| G06 | Thread safety | IMPLEMENTED | tracker header/callers; Single-owner contract; integration synchronization audit; blocker: Build/test blokován |
| G07 | Letadlo lifecycle/field update testy | IMPLEMENTED | `tests/core/station_location_tests.cpp`; CTest; blocker: CTest neběžel |
| H01 | Modulární RTL V3/V4, RTL2832U/R828D, SDRplay, Airspy, HackRF, SoapySDR, LimeSDR, USRP support matrix | IMPLEMENTED | `SDR_SUPPORT.md`, `SDR_COMPATIBILITY_MATRIX.md`; Doklad zdrojů/licencí; blocker: Hardware a upstream testy chybí |
| H02 | Technická/licenční analýza backendů | IMPLEMENTED | `LICENSES.md`, `RISKS.md`, SDR docs; Review upstream licencí; blocker: Backend výběr blokuje licence |
| H03 | Backend contract, lifecycle a buffers | IMPLEMENTED | `sdr/include/openadsb/sdr/ISdrDevice.hpp`, tests; Interface compile/test; blocker: Build blokován |
| H04 | Testovací fake backend | IMPLEMENTED | `tests/core/station_location_tests.cpp`, `tests/core/README.md`; Deterministické lifecycle, sample metadata a unknown ID assertions; CTest pending; blocker: C++ test framework/build absent |
| H05 | Skutečný RTL backend | BLOCKED | —; Licenční rozhodnutí + fyzický RTL-SDR V4/R828D test; blocker: GPL/driver compliance a hardware |
| I01 | Dashboard a receiver status | IMPLEMENTED | `desktop/qt/main.cpp`; Qt build/smoke test; blocker: Qt 6/CMake/compiler chybí |
| I02 | Aircraft list/detail propojený s core | IMPLEMENTED | `desktop/qt/main.cpp`; Projektový build a replay; blocker: Build blokován |
| I03 | IQ file replay přes core | IMPLEMENTED | `desktop/qt/main.cpp`; Fixture UI test; blocker: Qt build blokován |
| I04 | Map view bez falešných mapových dat | IMPLEMENTED | `desktop/qt/main.cpp`; UI smoke test; blocker: Qt build blokován |
| I05 | Station configuration | IMPLEMENTED | `desktop/qt/main.cpp`; Validation UI tests; blocker: Qt build blokován |
| I06 | SDR configuration/diagnostics/logs/output configuration | PLANNED | `desktop/qt/main.cpp`; UI tests; blocker: Skutečný SDR/output neexistuje |
| I07 | Multiplatform CMake Qt target | IMPLEMENTED | `desktop/qt/CMakeLists.txt`, root CMake; Qt configure/build na 3 OS; blocker: Qt dependency/license setup blokuje |
| J01 | Dashboard/aircraft detail/station UI | IMPLEMENTED | `app/src/main/java/**`; Android UI/instrumentation; blocker: JDK/SDK/Gradle chybí |
| J02 | Receiver status bez falešných dat | IMPLEMENTED | `MainActivity.kt`, `ReceiverService.kt`; UI test; blocker: Android test toolchain chybí |
| J03 | USB permission/device management | PLANNED | Android USB classes; Hardware permission tests; blocker: Bez receiver adapteru |
| J04 | Foreground service lifecycle | PLANNED | `ReceiverService.kt`; Android lifecycle test; blocker: Android toolchain chybí |
| J05 | JNI contract/build | IMPLEMENTED | `app/src/main/cpp/**`, `NativeBridge.kt`; Android CMake/JNI tests; blocker: Toolchain chybí |
| J06 | SQLite station persistence | IMPLEMENTED | `StationLocationRepository.kt`, tests; Android DB/instrumentation; blocker: Toolchain chybí |
| J07 | USB start/stop/detach/reconnect tests | PLANNED | Android USB/JNI; Physical device + SDR test; blocker: Hardware absent |
| K01 | Backend web service | PLANNED | `web/**`; Server build/tests; blocker: Runtime/API not selected |
| K02 | Dashboard/aircraft/station/receiver/config/diagnostics/logs UI | PLANNED | `web/**`; Browser and API integration tests; blocker: Backend absent |
| K03 | REST API | PLANNED | `web/**`, core service; Contract tests; blocker: No service layer |
| K04 | WebSocket | PLANNED | `web/**`; Protocol tests; blocker: No event/output service |
| K05 | Localhost default, opt-in LAN, auth, input validation | PLANNED | `SECURITY.md`, future web code; Threat model/security tests; blocker: No web server |
| L01 | Beast TCP 30005 output | PLANNED | future output module; Protocol integration tests; blocker: Event/output model absent |
| L02 | SBS/BaseStation TCP 30003 output | PLANNED | future output module; Protocol integration tests; blocker: Event/output model absent |
| L03 | JSON API and internal event stream | PLANNED | future output module; Contract and serialization tests; blocker: Backend service absent |
| L04 | Output config/validation/tests | PLANNED | future config module; Unit/integration tests; blocker: No output service |
| L05 | Official FR24/ADS-B Exchange documented integration only | BLOCKED | `INTEGRATIONS.md`; Official docs verification + approved endpoint; blocker: No sanctioned OpenADSB endpoint/feeder integration |
| M01 | README matches current product state | IMPLEMENTED | `README.md`; Claims reflect current decoder/UI sources and explicitly disclose unverified builds; blocker: Build evidence remains unavailable |
| M02 | Architecture matches code | IMPLEMENTED | `ARCHITECTURE.md`, `docs/**`; Updated current core, SDR contract, Android and Qt boundaries; blocker: Platform verification remains unavailable |
| M03 | Roadmap current | IMPLEMENTED | `ROADMAP.md`; Surface/velocity source work and remaining services/backends reflected; blocker: Work continues in later stages |
| M04 | Windows build guide | IMPLEMENTED | `WINDOWS_BUILD.md`; Commands review; run blocked until components installed; blocker: Windows tools absent |
| M05 | Generic build guide | IMPLEMENTED | `BUILDING.md`; Commands and exact configured Android versions checked against project files; blocker: Builds unverified |
| M06 | SDR support/licensing | IMPLEMENTED | `SDR_SUPPORT.md`, `LICENSES.md`; Source review; blocker: Hardware unsupported |
| M07 | Test results current | IMPLEMENTED | `TEST_RESULTS.md`; Commands, blocked attempts and unrun tests recorded separately; blocker: No C++/Android test run |
| M08 | API docs current | IMPLEMENTED | `API.md`, `docs/CORE_API.md`; Current core APIs and unimplemented scope checked against headers; blocker: C++ API not compiled |
| M09 | Contributing docs current | IMPLEMENTED | `CONTRIBUTING.md`; Build/test command references and workflow reviewed; blocker: Build toolchain absent |
| M10 | Preserve MIT and third-party fixture notice | IMPLEMENTED | `LICENSE`, `LICENSES.md`, fixture files; Diff/hash/notice inspection; blocker: None identified |
| N01 | Stabilizovat auditované code paths | PLANNED | `core/**`, platform code; Review + regression tests; blocker: Build blocked |
| N02 | Připravit CI jobs | PLANNED | `.github/workflows/android.yml`; Static review and future hosted run; blocker: Current job not published |
| N03 | Připravit Windows tooling/docs/scripts | IMPLEMENTED | `WINDOWS_BUILD.md`, `scripts/windows/**`; Script parse/negative-path checks; blocker: Components absent |
| N04 | Rozšířit decoder | PLANNED | `core/**`, tests; Independent vectors and future CTest; blocker: Build blocked |
| N05 | Rozšířit IQ pipeline | PLANNED | `core/**`, tests; synthetic + real fixture CTest; blocker: Build blocked |
| N06 | Rozšířit tracker | PLANNED | `core/**`, tests; lifecycle and quality cases; blocker: Depends on decoder fields |
| N07 | Pokračovat Qt/Android | PLANNED | `desktop/**`, `app/**`; Platform builds and UI tests; blocker: Qt/Android tools absent |
| N08 | SDR subsystem | PLANNED | `sdr/**`, docs; contract tests, license review; blocker: Driver/license/hardware blocker |
| N09 | Web/output services | PLANNED | `web/**`, future core service; API/integration/security tests; blocker: Architecture not implemented |
| N10 | Vrátit se k blokátorům a opravit | PLANNED | Checklist/report; Recheck after environment changes; blocker: No environment change yet |
| O01 | `ETAPA_1_3_REPORT.md` | IMPLEMENTED | `ETAPA_1_3_REPORT.md`; All-area status/evidence summarized; blocker: Build-dependent work remains blocked |
| O02 | `MULTIPLATFORM_BUILD_REPORT.md` | IMPLEMENTED | `MULTIPLATFORM_BUILD_REPORT.md`; Platform build states and exact blockers; blocker: Hosted CI not run |
| O03 | `WINDOWS_TOOLCHAIN_REPORT.md` | IMPLEMENTED | `WINDOWS_TOOLCHAIN_REPORT.md`; Exact current inventory and installation path; blocker: Missing MSVC/SDK/CMake/CTest |
| O04 | `ADS_B_DECODER_REPORT.md` | IMPLEMENTED | `ADS_B_DECODER_REPORT.md`; Feature, independent source vectors and unsupported scope; blocker: C++ assertions not run |
| O05 | `IQ_PIPELINE_REPORT.md` | BLOCKED | `IQ_PIPELINE_REPORT.md`; Reports counters and fixture identity, clearly leaves runtime counts unknown; blocker: CMake/compiler missing; real replay did not run |
| O06 | `SDR_BACKEND_REPORT.md` | IMPLEMENTED | `SDR_BACKEND_REPORT.md`; Contract, fake-test scope, license and hardware states; blocker: Production backend blocked |
| O07 | `TEST_RESULTS.md` current | IMPLEMENTED | `TEST_RESULTS.md`; Actual commands and status recorded; blocker: Build/test commands not available |
| O08 | Completion matrix every original requirement | IMPLEMENTED | `ETAPA_1_3_COMPLETION_MATRIX.md`; 118 checklist IDs across A–O are included with a report status and evidence/blocker; blocker: No requirement is omitted; remaining blockers are explicit |
| O09 | Final git/license/diff/blocker audit | IMPLEMENTED | checklist/reports; `git diff --check` exit 0, MIT license unchanged, fixture hash/notice verified, Git branch/status reviewed; blocker: Build/runtime blockers remain as recorded |
