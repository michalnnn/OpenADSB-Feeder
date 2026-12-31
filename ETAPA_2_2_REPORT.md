# Etapa 2.2 – oprava nálezů auditu

## Shrnutí

Pracovní větev zůstala develop, HEAD je bdc2133. Zachoval jsem existující necommitnuté změny Etap 2.0/2.1; nic nebylo resetováno, přepnuto, commitnuto ani odesláno. Nebyly instalovány závislosti ani přijímány licence.

Opraveny jsou TCP include pro POSIX/Android, jednoznačná pravidla gain/AGC, pravdivý stav ztráty IQ a CMake propojení SDR adaptéru s Android JNI targetem. Windows Release build a CTest prošly. Android NDK CMake sestavil všechny native targety včetně JNI knihovny. Android APK, Linux/macOS, Qt ani fyzický SDR hardware nebyly ověřeny.

## Nálezy auditu

| Nález | Původní stav | Oprava a soubory | Regresní test | Skutečný výsledek |
|---|---|---|---|---|
| A – IPPROTO_TCP | POSIX/Android větev používala IPPROTO_TCP bez include, který jej deklaruje. Windows používá Winsock. | Přidán netinet/in.h jen do POSIX include větve v sdr/src/RtlTcpClient.cpp; Windows winsock2.h/ws2tcpip.h zůstaly zachovány. | Kompilace rtl_tcp client targetu ve Windows a Android NDK. | IMPLEMENTED; BUILD VERIFIED. Windows Release build a Android NDK all-target build skončily exit 0. Linux/macOS NOT RUN. |
| B – gain a AGC | Bylo možné vypnout tuner AGC bez gainu, případně předat gain společně s AGC; ruční režim tak neměl jednoznačný příkaz. | Společný validateDeviceConfig v sdr/include/openadsb/sdr/ISdrDevice.hpp; stejné pravidlo v RtlTcpDevice a Client::configure; bezpečné odmítnutí nefinite/rozsahově nepřenositelného gainu v sdr/src/RtlTcpDevice.cpp. | tests/core/rtl_tcp_client_tests.cpp a tests/core/station_location_tests.cpp testují čtyři dvojice AGC/gain a odmítnutí NaN i gain hodnoty mimo int32 rozsah; invalidní config nesmí odeslat žádný rtl_tcp byte; validní ruční gain kontroluje přesnou sekvenci příkazů. | IMPLEMENTED; TESTED. Windows CTest 3/3 PASS. Tunerem podporovaný gain krok nelze protokolem potvrdit, protože rtl_tcp příkazy nepotvrzuje; software kontroluje konečnost a rozsah protokolového integeru. |
| C – overrun IQ | Adapter nastavoval overrun=false bez měření ztráty. rtl_tcp neposkytuje spolehlivý čítač ani sekvenční číslo vzorků. | Boolean nahrazen OverrunStatus { Unknown, NoOverrun, Overrun } v ISdrDevice.hpp. RtlTcpDevice nastavuje Unknown; NoOverrun/Overrun mohou použít adaptéry s vlastní spolehlivou telemetrií. Test double používá známé stavy a rtl_tcp regresní test ověřuje Unknown. | tests/core/station_location_tests.cpp a tests/core/rtl_tcp_client_tests.cpp. | IMPLEMENTED; TESTED. Windows CTest 3/3 PASS. Ztráta vzorků z rtl_tcp zůstává UNKNOWN, není vydávána za změřenou. |
| D – JNI/CMake | Android JNI target linkoval jen core a SDR API; neměl link dependency na rtl_tcp client ani RtlTcpDevice. | app/src/main/cpp/CMakeLists.txt nyní linkuje openadsb_core a openadsb_rtl_tcp_device. sdr/CMakeLists.txt deklaruje client jako privátní dependency adaptéru. Linkovací příkaz JNI obsahuje static archive adaptéru i klienta. | Android NDK CMake all-target build a samostatný target openadsb_native; kontrola skutečného Ninja link command. | IMPLEMENTED; BUILD VERIFIED. Všechny targety i libopenadsb_native.so build skončily exit 0. JNI bridge zatím nevolá SDR API; Android USB ani Kotlin receiver API přidány nebyly. |
| E – Threads | openadsb_rtl_tcp_device používá mutexy, ale nedeklaroval přenosnou CMake thread dependency. | sdr/CMakeLists.txt volá find_package(Threads REQUIRED) a linkuje Threads::Threads jako veřejnou dependency zařízení. core/CMakeLists.txt zachovává dependency test targetu. | Windows Release a Android NDK konfigurace/build. | IMPLEMENTED; BUILD VERIFIED. Windows a Android NDK CMake prošly. Android link command obsahuje -pthread. Linux/macOS NOT RUN. |
| F – dokumentační rozpory | Architektura a SDR texty popisovaly neexistující backend/build a boolean overrun. | Sjednoceny ARCHITECTURE.md, README.md, docs/CORE_API.md, SDR_SUPPORT.md, SDR_COMPATIBILITY_MATRIX.md, SDR_BACKEND_REPORT.md, MULTIPLATFORM_READINESS_REPORT.md a TEST_RESULTS.md. | Kontrola zdrojů, reportů, stavu buildů a git diff --check. | IMPLEMENTED. Dokumentace rozlišuje externí rtl_tcp transport, přímé USB, JNI link/build a nepřítomné runtime ovládání. |

## Ověření

### Windows Release

Použitý CMake byl pod Visual Studio; cmake.exe není v aktuálním PATH.

    & 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' -S . -B build-windows-etapa-1-9 -DBUILD_TESTING=ON
    Exit 0 — configure/generate PASS

    & 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' --build build-windows-etapa-1-9 --config Release --parallel 1
    Exit 0 — Windows Release build PASS

    & 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe' --test-dir build-windows-etapa-1-9 -C Release --output-on-failure --verbose
    Exit 0 — 3/3 CTest tests PASS

CTest výsledky:
- openadsb_core_tests: PASS; includes the repository fixture replay.
- openadsb_rtl_tcp_tests: PASS; lifecycle, gain/AGC, cancellation, reconnect and IQ forwarding.
- openadsb_rtl_tcp_probe_fixture: PASS.

Samostatný skutečně spuštěný fixture příkaz:

    build-windows-etapa-1-9\core\Release\openadsb_rtl_tcp_probe.exe --replay-u8iq tests\core\fixtures\dump1090-modes1.bin
    Exit 0 — processed_iq_samples=356868, preamble_candidates=728, candidate_frames=207, crc_valid_df17_frames=142, decoded_messages=142, tracked_aircraft=1

### Android NDK

Použité komponenty: Android SDK CMake 3.22.1, NDK 27.0.12077973, Ninja, ABI arm64-v8a, platform android-26. Build adresář zůstal v existujícím ignorovaném build-windows-etapa-1-9/android-native-audit.

    C:\Users\uzivatel\AppData\Local\Android\Sdk\cmake\3.22.1\bin\cmake.exe -S app\src\main\cpp -B build-windows-etapa-1-9\android-native-audit -G Ninja -DCMAKE_MAKE_PROGRAM=C:\Users\uzivatel\AppData\Local\Android\Sdk\cmake\3.22.1\bin\ninja.exe -DCMAKE_TOOLCHAIN_FILE=C:\Users\uzivatel\AppData\Local\Android\Sdk\ndk\27.0.12077973\build\cmake\android.toolchain.cmake -DANDROID_NDK=C:\Users\uzivatel\AppData\Local\Android\Sdk\ndk\27.0.12077973 -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 -DCMAKE_BUILD_TYPE=Release
    Exit 0 — Android configure/generate PASS

    C:\Users\uzivatel\AppData\Local\Android\Sdk\cmake\3.22.1\bin\cmake.exe --build build-windows-etapa-1-9\android-native-audit --parallel 1
    Exit 0 — all native targets PASS

    C:\Users\uzivatel\AppData\Local\Android\Sdk\cmake\3.22.1\bin\cmake.exe --build build-windows-etapa-1-9\android-native-audit --target openadsb_native --parallel 1
    Exit 0 — JNI target PASS

Po poslední změně společného headeru Android NDK build zkompiloval RtlTcpDevice.cpp, znovu vytvořil adapter archive a relinkoval JNI shared library (3 Ninja kroky, exit 0); samostatný JNI target poté skončil exit 0 jako up-to-date. Link command obsahuje libopenadsb_rtl_tcp_device.a a libopenadsb_rtl_tcp_client.a. Gradle/APK build a instrumentační testy nebyly spuštěny.

### Licence a whitespace

    git diff --check
    Exit 0 — bez whitespace chyb; Git pouze oznámil běžné LF-to-CRLF konverzní upozornění.

    & 'C:\Program Files\Git\bin\bash.exe' scripts/check-licenses.sh
    Exit 0 — Project MIT license and BSD-3-Clause fixture notices verified.

git diff -- LICENSE LICENSES.md byl prázdný; licence projektu ani third-party notice nebyly změněny.

## Co nebylo ověřeno

| Oblast | Stav | Důvod |
|---|---|---|
| Linux CMake/build/CTest | NOT RUN | Linux prostředí není dostupné |
| macOS CMake/build/CTest | NOT RUN | macOS prostředí není dostupné |
| Qt build | NOT RUN | Qt 6/qmake nebyly lokálně dostupné |
| Android Gradle APK | NOT RUN | V projektu není Gradle Wrapper a lokální Gradle 8.9 není dostupný |
| Android unit/instrumentační/device testy | NOT RUN | Gradle 8.9 a wrapper nejsou dostupné; adb devices vrátil prázdný seznam zařízení |
| Fyzický RTL-SDR hardware | NOT RUN | Nebyl připojen ani použit skutečný rtl_tcp/SDR session |
| Hardware gain potvrzení | BLOCKED | rtl_tcp nevrací ACK ani seznam podporovaných gain hodnot |
| Přímé USB backendy | PLANNED/BLOCKED | Nejsou implementovány; tato etapa je nepřidávala |

## Licence a bezpečnostní rozsah

MIT licence a BSD-3-Clause fixture notice zůstaly beze změny. Nebyl přidán žádný GPL/AGPL/proprietární balíček, SDK, DLL ani EXE. rtl_tcp adapter má default localhost endpoint; tato etapa neměnila síťové chování ani protokol.

## Závěr

Nálezy A až F jsou opravené. Windows Release build, CTest, fixture replay, Android NDK native build, JNI target, licenční kontrola a whitespace kontrola jsou ověřené. Zůstává neověřený Android APK/device provoz, Linux/macOS/Qt, fyzické SDR a direct USB. RtlTcpDevice je síťový adapter, nikoli hotová přímá USB nebo Android receiver integrace.