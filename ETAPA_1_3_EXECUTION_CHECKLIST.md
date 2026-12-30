# Etapa 1.3 — Execution checklist

Stavy jsou z omezeného slovníku zadaného uživatelem. `IMPLEMENTED` znamená, že je v pracovním stromu odpovídající zdroj nebo konfigurace; neznamená úspěšný build, běh testu ani ověřený hardware. Build a test stavy se zvednou pouze po skutečném spuštění.

## A — Kompletní audit a stabilizace

| ID | Požadovaný výsledek | Stav | Změněné soubory | Ověření | Blokátor |
|---|---|---|---|---|---|
| A01 | Audit C++ core, datových modelů a duplicit | IN PROGRESS | `core/**` | Projít API/implementace/diff a opravit regresně testovatelnou chybu | C++ build zatím nedostupný |
| A02 | Audit Android UI a životního cyklu | IMPLEMENTED | `app/src/main/java/org/openadsb/feeder/MainActivity.kt`, `ReceiverService.kt`, `StationLocationRepository.kt`, Android tests | UI/database/JNI call-path reviewed; Android build and instrumentation not run | JDK/SDK/Gradle/ADB unavailable |
| A03 | Audit JNI ownership a error handling | IMPLEMENTED | `app/src/main/cpp/native_bridge.cpp`, `NativeBridge.kt`, JNI tests | Current JNI is stateless and owns no FD/buffer; negative/valid station assertions exist but native build/test not run | CMake/NDK/JDK unavailable |
| A04 | Audit receiver pipeline | IMPLEMENTED | `core/src/receiver_pipeline.cpp`, `core/include/openadsb/receiver_pipeline.hpp` | Projektové testy bloků, chyb a tracker handoff | Testy nelze spustit |
| A05 | Audit IQ demodulatoru | IMPLEMENTED | `core/src/iq_demodulator.cpp`, `core/include/openadsb/iq_demodulator.hpp` | Syntetické bloky + reálné fixture v CTest | CMake/MSVC/CTest chybí |
| A06 | Audit DF17/Mode S dekodéru | IMPLEMENTED | `core/src/modes.cpp`, `core/include/openadsb/modes.hpp` | Nezávislé vektory a CRC testy | Build/test blokován |
| A07 | Audit CPR, souřadnic a časů | IMPLEMENTED | `core/src/cpr.cpp`, `core/include/openadsb/cpr.hpp` | Publikovaný even/odd vektor, stale/reversed páry | Build/test blokován |
| A08 | Audit aircraft trackeru, paměťových limitů a thread contractu | IMPLEMENTED | `core/src/aircraft_tracker.cpp`, `core/include/openadsb/aircraft_tracker.hpp` | Životní cyklus, stale expiry, limity, caller synchronization | Build/test blokován |
| A09 | Audit SQLite repository | IMPLEMENTED | `app/src/main/java/org/openadsb/feeder/StationLocationRepository.kt`, Android repository tests | Input, confirmation, transaction and load paths reviewed; instrumentation source exists | Android toolchain/device unavailable |
| A10 | Audit Qt shell a capture replay | IMPLEMENTED | `desktop/qt/**` | Qt configure/build a UI smoke test | Qt 6/CMake/compiler chybí |
| A11 | Audit CMake platform targets | IN PROGRESS | `CMakeLists.txt`, `core/CMakeLists.txt`, `sdr/CMakeLists.txt`, `desktop/qt/CMakeLists.txt`, `app/src/main/cpp/CMakeLists.txt` | Configure/build na Windows/Linux/macOS | Windows toolchain chybí; CI zatím jen lokální změna |
| A12 | Audit GitHub Actions a reportů | IN PROGRESS | `.github/workflows/android.yml`, `TEST_RESULTS.md` | Workflow diff, remote refs; skutečné CI až po publikaci | GitHub CLI chybí; nesmí se pushovat |
| A13 | Audit dokumentace a licencí | IMPLEMENTED | `LICENSE`, `LICENSES.md`, `tests/core/fixtures/**`, docs | MIT diff, fixture SHA-256 and full BSD notice inspected | No new runtime license selected |
| A14 | Audit bezpečnosti, času a přenositelnosti | IN PROGRESS | `core/**`, `app/**`, `desktop/**`, `scripts/**` | Known key/token and binary scans; code review; platform builds remain necessary | Target toolchains unavailable; no maintained secret scanner approved |

## B — GitHub Actions

| ID | Požadovaný výsledek | Stav | Změněné soubory | Ověření | Blokátor |
|---|---|---|---|---|---|
| B01 | Ubuntu/Windows/macOS C++17 matice | IMPLEMENTED | `.github/workflows/android.yml` | Ověřit YAML/diff; remote run na třech OS | Matice není v `HEAD`/remote refs; bez push/PR |
| B02 | CMake konfigurace na všech třech OS | IMPLEMENTED | `.github/workflows/android.yml`, `CMakeLists.txt` | CMake configure v CI | Remote job zatím neexistuje |
| B03 | CTest v CI | IMPLEMENTED | `.github/workflows/android.yml`, `core/CMakeLists.txt` | CTest verbose output | Remote job zatím neexistuje |
| B04 | Reálný IQ fixture test | IMPLEMENTED | `tests/core/station_location_tests.cpp`, `tests/core/fixtures/**` | Skutečný OpenADSB `ReceiverPipeline` test | Lokální C++ toolchain chybí |
| B05 | Syntetické IQ/protokolové testy oddělené od fixture | IMPLEMENTED | `tests/core/station_location_tests.cpp`, `tests/core/README.md` | CTest assertions a oddělené výstupy | Testy neběžely |
| B06 | Qt desktop build v CI při bezpečné dostupnosti Qt | BLOCKED | `desktop/qt/CMakeLists.txt`, workflow | Qt 6 build | Qt instalace/redistribuční podmínky nejsou schválené; bez závislosti nepřidávat |
| B07 | Android Gradle build | IMPLEMENTED | `.github/workflows/android.yml`, `app/build.gradle.kts` | `assembleDebug` v CI | SDK licence musejí být předem přijaté správcem; remote běh není dostupný |
| B08 | Android JNI build | IMPLEMENTED | `.github/workflows/android.yml`, `app/src/main/cpp/CMakeLists.txt` | `:app:externalNativeBuildDebug` | Android SDK/NDK/Gradle remote run není ověřen |
| B09 | Kontrola licencí | IMPLEMENTED | `scripts/check-licenses.sh`, `.github/workflows/android.yml`, license/fixture files | PowerShell verified MIT/BSD notice clauses and fixture SHA-256; CI script source is prepared but Git Bash startup is blocked locally | Remote CI requires publishing the workflow change |
| B10 | Kontrola tajných údajů | BLOCKED | repository content scan only | Existing workspace scan found no known key/token patterns; no CI scanner added | A maintained scanner would add a third-party tool/action without approval; simple regex is not a reliable substitute |
| B11 | Formát/whitespace kontrola | IMPLEMENTED | `.github/workflows/android.yml`, `git diff --check` | Local diff check; CI compares event base to current SHA | Workflow change is not published |
| B12 | Upload test reportů a relevantních build artefaktů | IMPLEMENTED | `.github/workflows/android.yml` | CTest JUnit XML and Android APK upload steps; remote artifact existence pending | Hosted CI has not run the local workflow |

## C — Lokální Windows build

| ID | Požadovaný výsledek | Stav | Změněné soubory | Ověření | Blokátor |
|---|---|---|---|---|---|
| C01 | Přesný inventory VS/MSVC/SDK/CMake/CTest/Ninja/Qt/JDK/Android/Gradle | IMPLEMENTED | `ETAPA_1_2_REPORT.md`, tento checklist | `vswhere`, registry/path/Get-Command | Chybějící komponenty nelze instalovat bez souhlasu |
| C02 | `WINDOWS_BUILD.md` s jednoduchým postupem | IMPLEMENTED | `WINDOWS_BUILD.md` | Projít na clean Windows install | Žádný MSVC/SDK/CMake k ověření |
| C03 | Bezpečný PowerShell toolchain check | TESTED | `scripts/windows/check-toolchain.ps1` | Skript spuštěn; přesně vypsal chybějící toolchain a vrátil exit code 1 | C++ toolchain chybí; test záměrně skončil BLOCKED |
| C04 | Bezpečný CMake configure script | IMPLEMENTED | `scripts/windows/configure-core.ps1` | PowerShell parser + chybějící-CMake guard | CMake chybí |
| C05 | Bezpečný C++ build script | IMPLEMENTED | `scripts/windows/build-core.ps1` | PowerShell parser + nezkonfigurovaný-build guard | MSVC/build chybí |
| C06 | Bezpečný CTest script | IMPLEMENTED | `scripts/windows/test-core.ps1` | PowerShell parser + chybějící CTest konfigurace | CTest chybí |
| C07 | Qt build script bez instalace/licence | IMPLEMENTED | `scripts/windows/build-qt.ps1` | PowerShell parser + missing Qt guard | Qt chybí |

## D — ADS-B decoder

| ID | Požadovaný výsledek | Stav | Změněné soubory | Ověření | Blokátor |
|---|---|---|---|---|---|
| D01 | DF17 CRC a identifikace | IMPLEMENTED | `core/src/modes.cpp`, tests | Nezávislý KLM1023 vektor | Build/test blokován |
| D02 | Další Mode S DF typy | NOT STARTED | `core/src/modes.cpp`, model/tests | Referenční Mode S vektory | Potřebuje návrh modelu a testování |
| D03 | Airborne position/altitude/CPR | IMPLEMENTED | `core/src/modes.cpp`, `core/src/cpr.cpp`, tests | Nezávislé parity/altitude/coordinate assertions | Build/test blokován |
| D04 | Surface position a CPR | IMPLEMENTED | `core/src/cpr.cpp`, `core/src/modes.cpp`, tracker/model/tests | Publikovaný even/odd pair, reference location, movement/track expectations | C++ tests not run; CMake/MSVC missing |
| D05 | Airborne velocity, heading, speed, vertical rate | IMPLEMENTED | `core/src/modes.cpp`, model/tracker/tests | Nezávislé TC19 subtypes 1/3 reference; source tests for 2/4 scale | C++ tests not run; CMake/MSVC missing |
| D06 | Emergency status a squawk | NOT STARTED | `core/src/modes.cpp`, model/tests | Nezávislé DF17 type-code reference | Nutná implementace a nezávislé vektory |
| D07 | Altitude/surveillance status a invalid values | IN PROGRESS | `core/src/modes.cpp`, tests | Q/M bit boundary a parity/CRC testy | Build/test blokován |
| D08 | Rozlišení supported vs unsupported typů | NOT STARTED | `core/include/openadsb/modes.hpp`, model/tests | Table-driven testy všech rozmezí | API návrh |
| D09 | NIC/NAC/SIL quality metadata | NOT STARTED | `core/src/modes.cpp`, common model/tests | ADS-B field reference vektory | Nutná důvěryhodná reference |
| D10 | Stale data a validace polohových/rychlostních hodnot | IN PROGRESS | CPR/tracker/model/tests | Časové hranice, rozsahy a invalid value testy | Build/test blokován |

## E — IQ pipeline

| ID | Požadovaný výsledek | Stav | Změněné soubory | Ověření | Blokátor |
|---|---|---|---|---|---|
| E01 | IQ sample conversion | IMPLEMENTED | `core/src/iq_demodulator.cpp`, tests | u8 I/Q a invalid byte testy | Testy neběžely |
| E02 | Buffer/chunk management a různé hranice | IMPLEMENTED | `core/src/iq_demodulator.cpp`, tests | Source regression loops every single-frame two-block split and tests two frames in one block | C++ tests not run |
| E03 | Preamble, PPM slicing a frame extraction | IMPLEMENTED | `core/src/iq_demodulator.cpp`, tests | Syntetické pulse vectors + fixture | Testy neběžely |
| E04 | CRC validation a tracker handoff | IMPLEMENTED | `core/src/receiver_pipeline.cpp`, tests | Valid/invalid CRC testy | Testy neběžely |
| E05 | Ztracené vzorky, nefinite samples, šum a poškozené rámce | IMPLEMENTED | IQ core/tests | Source checks discontinuity reset, NaN rejection, uniform background and CRC-invalid frame | C++ tests not run |
| E06 | Benchmarky | NOT APPLICABLE | — | Až po spolehlivém build/test toolchainu | Není ověřitelný běh |

## F — Reálná IQ data

| ID | Požadovaný výsledek | Stav | Změněné soubory | Ověření | Blokátor |
|---|---|---|---|---|---|
| F01 | Zachovat `modes1.bin` BSD-3-Clause | IMPLEMENTED | `tests/core/fixtures/**`, `LICENSES.md` | SHA-256, license/notice text | Bez blokátoru |
| F02 | Test přes OpenADSB ReceiverPipeline | IMPLEMENTED | `tests/core/station_location_tests.cpp` | CTest skutečný běh | C++ toolchain chybí |
| F03 | Oddělit syntetické, reálné a analytické vstupy | IMPLEMENTED | `tests/core/README.md`, fixture | Source review | CTest neběžel |
| F04 | Zaznamenat bloky/vzorky/preambule/frame/CRC/messages/ICAO/aircraft | IN PROGRESS | IQ statistics, tests, reports | CTest verbose výstup s reálnými hodnotami | Build/test blokován |

## G — Aircraft tracker

| ID | Požadovaný výsledek | Stav | Změněné soubory | Ověření | Blokátor |
|---|---|---|---|---|---|
| G01 | Identifikace a callsign update podle ICAO | IMPLEMENTED | tracker/model/tests | Vektorové a lifecycle testy | Build/test blokován |
| G02 | Position/altitude update | IMPLEMENTED | tracker/model/tests | CPR reference test | Build/test blokován |
| G03 | Speed/course/vertical-rate update | IMPLEMENTED | `core/include/openadsb/aircraft_tracker.hpp`, `core/src/aircraft_tracker.cpp`, tests | Published velocity vectors in source; CTest pending | C++ test toolchain missing |
| G04 | Last received, data age, quality | IN PROGRESS | tracker/model/tests | Monotonic time/stale/quality testy | Quality fields nejsou dekódovány |
| G05 | Stale expiry a memory bounds | IMPLEMENTED | tracker/tests | Stale a capacity testy | Build/test blokován |
| G06 | Thread safety | IMPLEMENTED | tracker header/callers | Single-owner contract; integration synchronization audit | Build/test blokován |
| G07 | Letadlo lifecycle/field update testy | IMPLEMENTED | `tests/core/station_location_tests.cpp` | CTest | CTest neběžel |

## H — SDR architektura

| ID | Požadovaný výsledek | Stav | Změněné soubory | Ověření | Blokátor |
|---|---|---|---|---|---|
| H01 | Modulární RTL V3/V4, RTL2832U/R828D, SDRplay, Airspy, HackRF, SoapySDR, LimeSDR, USRP support matrix | IMPLEMENTED | `SDR_SUPPORT.md`, `SDR_COMPATIBILITY_MATRIX.md` | Doklad zdrojů/licencí | Hardware a upstream testy chybí |
| H02 | Technická/licenční analýza backendů | IMPLEMENTED | `LICENSES.md`, `RISKS.md`, SDR docs | Review upstream licencí | Backend výběr blokuje licence |
| H03 | Backend contract, lifecycle a buffers | IMPLEMENTED | `sdr/include/openadsb/sdr/ISdrDevice.hpp`, tests | Interface compile/test | Build blokován |
| H04 | Testovací fake backend | IMPLEMENTED | `tests/core/station_location_tests.cpp`, `tests/core/README.md` | Deterministické lifecycle, sample metadata a unknown ID assertions; CTest pending | C++ test framework/build absent |
| H05 | Skutečný RTL backend | BLOCKED | — | Licenční rozhodnutí + fyzický RTL-SDR V4/R828D test | GPL/driver compliance a hardware |

## I — Qt desktop

| ID | Požadovaný výsledek | Stav | Změněné soubory | Ověření | Blokátor |
|---|---|---|---|---|---|
| I01 | Dashboard a receiver status | IMPLEMENTED | `desktop/qt/main.cpp` | Qt build/smoke test | Qt 6/CMake/compiler chybí |
| I02 | Aircraft list/detail propojený s core | IMPLEMENTED | `desktop/qt/main.cpp` | Projektový build a replay | Build blokován |
| I03 | IQ file replay přes core | IMPLEMENTED | `desktop/qt/main.cpp` | Fixture UI test | Qt build blokován |
| I04 | Map view bez falešných mapových dat | IMPLEMENTED | `desktop/qt/main.cpp` | UI smoke test | Qt build blokován |
| I05 | Station configuration | IMPLEMENTED | `desktop/qt/main.cpp` | Validation UI tests | Qt build blokován |
| I06 | SDR configuration/diagnostics/logs/output configuration | IN PROGRESS | `desktop/qt/main.cpp` | UI tests | Skutečný SDR/output neexistuje |
| I07 | Multiplatform CMake Qt target | IMPLEMENTED | `desktop/qt/CMakeLists.txt`, root CMake | Qt configure/build na 3 OS | Qt dependency/license setup blokuje |

## J — Android

| ID | Požadovaný výsledek | Stav | Změněné soubory | Ověření | Blokátor |
|---|---|---|---|---|---|
| J01 | Dashboard/aircraft detail/station UI | IMPLEMENTED | `app/src/main/java/**` | Android UI/instrumentation | JDK/SDK/Gradle chybí |
| J02 | Receiver status bez falešných dat | IMPLEMENTED | `MainActivity.kt`, `ReceiverService.kt` | UI test | Android test toolchain chybí |
| J03 | USB permission/device management | NOT STARTED | Android USB classes | Hardware permission tests | Bez receiver adapteru |
| J04 | Foreground service lifecycle | IN PROGRESS | `ReceiverService.kt` | Android lifecycle test | Android toolchain chybí |
| J05 | JNI contract/build | IMPLEMENTED | `app/src/main/cpp/**`, `NativeBridge.kt` | Android CMake/JNI tests | Toolchain chybí |
| J06 | SQLite station persistence | IMPLEMENTED | `StationLocationRepository.kt`, tests | Android DB/instrumentation | Toolchain chybí |
| J07 | USB start/stop/detach/reconnect tests | NOT STARTED | Android USB/JNI | Physical device + SDR test | Hardware absent |

## K — Web administration

| ID | Požadovaný výsledek | Stav | Změněné soubory | Ověření | Blokátor |
|---|---|---|---|---|---|
| K01 | Backend web service | NOT STARTED | `web/**` | Server build/tests | Runtime/API not selected |
| K02 | Dashboard/aircraft/station/receiver/config/diagnostics/logs UI | NOT STARTED | `web/**` | Browser and API integration tests | Backend absent |
| K03 | REST API | NOT STARTED | `web/**`, core service | Contract tests | No service layer |
| K04 | WebSocket | NOT STARTED | `web/**` | Protocol tests | No event/output service |
| K05 | Localhost default, opt-in LAN, auth, input validation | NOT STARTED | `SECURITY.md`, future web code | Threat model/security tests | No web server |

## L — Output manager

| ID | Požadovaný výsledek | Stav | Změněné soubory | Ověření | Blokátor |
|---|---|---|---|---|---|
| L01 | Beast TCP 30005 output | NOT STARTED | future output module | Protocol integration tests | Event/output model absent |
| L02 | SBS/BaseStation TCP 30003 output | NOT STARTED | future output module | Protocol integration tests | Event/output model absent |
| L03 | JSON API and internal event stream | NOT STARTED | future output module | Contract and serialization tests | Backend service absent |
| L04 | Output config/validation/tests | NOT STARTED | future config module | Unit/integration tests | No output service |
| L05 | Official FR24/ADS-B Exchange documented integration only | BLOCKED | `INTEGRATIONS.md` | Official docs verification + approved endpoint | No sanctioned OpenADSB endpoint/feeder integration |

## M — Dokumentace

| ID | Požadovaný výsledek | Stav | Změněné soubory | Ověření | Blokátor |
|---|---|---|---|---|---|
| M01 | README matches current product state | IMPLEMENTED | `README.md` | Claims reflect current decoder/UI sources and explicitly disclose unverified builds | Build evidence remains unavailable |
| M02 | Architecture matches code | IMPLEMENTED | `ARCHITECTURE.md`, `docs/**` | Updated current core, SDR contract, Android and Qt boundaries | Platform verification remains unavailable |
| M03 | Roadmap current | IMPLEMENTED | `ROADMAP.md` | Surface/velocity source work and remaining services/backends reflected | Work continues in later stages |
| M04 | Windows build guide | IMPLEMENTED | `WINDOWS_BUILD.md` | Commands review; run blocked until components installed | Windows tools absent |
| M05 | Generic build guide | IMPLEMENTED | `BUILDING.md` | Commands and exact configured Android versions checked against project files | Builds unverified |
| M06 | SDR support/licensing | IMPLEMENTED | `SDR_SUPPORT.md`, `LICENSES.md` | Source review | Hardware unsupported |
| M07 | Test results current | IMPLEMENTED | `TEST_RESULTS.md` | Commands, blocked attempts and unrun tests recorded separately | No C++/Android test run |
| M08 | API docs current | IMPLEMENTED | `API.md`, `docs/CORE_API.md` | Current core APIs and unimplemented scope checked against headers | C++ API not compiled |
| M09 | Contributing docs current | IMPLEMENTED | `CONTRIBUTING.md` | Build/test command references and workflow reviewed | Build toolchain absent |
| M10 | Preserve MIT and third-party fixture notice | IMPLEMENTED | `LICENSE`, `LICENSES.md`, fixture files | Diff/hash/notice inspection | None identified |

## N — Průběžný autonomní cyklus

| ID | Požadovaný výsledek | Stav | Změněné soubory | Ověření | Blokátor |
|---|---|---|---|---|---|
| N01 | Stabilizovat auditované code paths | IN PROGRESS | `core/**`, platform code | Review + regression tests | Build blocked |
| N02 | Připravit CI jobs | IN PROGRESS | `.github/workflows/android.yml` | Static review and future hosted run | Current job not published |
| N03 | Připravit Windows tooling/docs/scripts | IMPLEMENTED | `WINDOWS_BUILD.md`, `scripts/windows/**` | Script parse/negative-path checks | Components absent |
| N04 | Rozšířit decoder | IN PROGRESS | `core/**`, tests | Independent vectors and future CTest | Build blocked |
| N05 | Rozšířit IQ pipeline | IN PROGRESS | `core/**`, tests | synthetic + real fixture CTest | Build blocked |
| N06 | Rozšířit tracker | NOT STARTED | `core/**`, tests | lifecycle and quality cases | Depends on decoder fields |
| N07 | Pokračovat Qt/Android | IN PROGRESS | `desktop/**`, `app/**` | Platform builds and UI tests | Qt/Android tools absent |
| N08 | SDR subsystem | IN PROGRESS | `sdr/**`, docs | contract tests, license review | Driver/license/hardware blocker |
| N09 | Web/output services | NOT STARTED | `web/**`, future core service | API/integration/security tests | Architecture not implemented |
| N10 | Vrátit se k blokátorům a opravit | IN PROGRESS | Checklist/report | Recheck after environment changes | No environment change yet |

## O — Reporty a závěrečný audit

| ID | Požadovaný výsledek | Stav | Změněné soubory | Ověření | Blokátor |
|---|---|---|---|---|---|
| O01 | `ETAPA_1_3_REPORT.md` | IMPLEMENTED | `ETAPA_1_3_REPORT.md` | All-area status/evidence summarized | Build-dependent work remains blocked |
| O02 | `MULTIPLATFORM_BUILD_REPORT.md` | IMPLEMENTED | `MULTIPLATFORM_BUILD_REPORT.md` | Platform build states and exact blockers | Hosted CI not run |
| O03 | `WINDOWS_TOOLCHAIN_REPORT.md` | IMPLEMENTED | `WINDOWS_TOOLCHAIN_REPORT.md` | Exact current inventory and installation path | Missing MSVC/SDK/CMake/CTest |
| O04 | `ADS_B_DECODER_REPORT.md` | IMPLEMENTED | `ADS_B_DECODER_REPORT.md` | Feature, independent source vectors and unsupported scope | C++ assertions not run |
| O05 | `IQ_PIPELINE_REPORT.md` | BLOCKED | `IQ_PIPELINE_REPORT.md` | Reports counters and fixture identity, clearly leaves runtime counts unknown | CMake/compiler missing; real replay did not run |
| O06 | `SDR_BACKEND_REPORT.md` | IMPLEMENTED | `SDR_BACKEND_REPORT.md` | Contract, fake-test scope, license and hardware states | Production backend blocked |
| O07 | `TEST_RESULTS.md` current | IMPLEMENTED | `TEST_RESULTS.md` | Actual commands and status recorded | Build/test commands not available |
| O08 | Completion matrix every original requirement | IMPLEMENTED | `ETAPA_1_3_COMPLETION_MATRIX.md` | 118 checklist IDs across A–O are included with a report status and evidence/blocker | No requirement is omitted; remaining blockers are explicit |
| O09 | Final git/license/diff/blocker audit | IMPLEMENTED | checklist/reports | `git diff --check` exit 0, MIT license unchanged, fixture hash/notice verified, Git branch/status reviewed | Build/runtime blockers remain as recorded |
