# Etapa 2.1 – Nezávislý technický audit Etapy 2.0

## Shrnutí

Větev je `develop`, HEAD `bdc2133` (`bdc21331702196f7335c4f9aedc7b9dc7b21d213`). Před auditem už pracovní strom obsahoval necommitnuté změny Etapy 2.0. Zachoval jsem je; zdrojový kód, testy, CMake a stávající reporty jsem v rámci auditu neupravoval. Přidal jsem pouze tento auditní report. Žádný commit ani push neproběhl.

Windows Release sestavení a CTest byly v hlavním projektu znovu provedeny a prošly. Android NDK JNI target `openadsb_native` se také sestavil. Samostatný Android CMake all-target build selhal v rtl_tcp klientu na nedeklarovaném `IPPROTO_TCP`; Gradle APK build nebyl spuštěn. Fyzický SDR hardware nebyl testován.

## Nálezy podle závažnosti

### HIGH — Android/portable all-target sestavení selhává v rtl_tcp klientu

`RtlTcpClient.cpp:228` používá `IPPROTO_TCP`, ale POSIX include větev neobsahuje `<netinet/in.h>`. Android NDK clang sestavení všech CMake targetů tuto chybu reprodukovalo. Pravděpodobný dopad na Linux/macOS je označen jako riziko, nikoli jako potvrzený výsledek, protože tyto platformy zde spuštěny nebyly.

- Android NDK CMake configure: **PASS**, exit 0.
- Build všech targetů: **FAIL**, exit 1, `use of undeclared identifier 'IPPROTO_TCP'`.
- Build targetu `openadsb_native`: **PASS**, exit 0, vznikl `libopenadsb_native.so`.
- Důvod odlišných výsledků: JNI target linkuje `openadsb_core` a `openadsb_sdr_api`, ne `openadsb_rtl_tcp_device` ani `openadsb_rtl_tcp_client`. Samostatný JNI build proto nekontroluje adapter.

Doporučení: doplnit správný POSIX header v `RtlTcpClient.cpp` a následně spustit celý CMake/CTest na Linuxu, macOS a Android NDK. V tomto auditu nebyla oprava provedena.

### HIGH — neúplná konfigurace AGC může přepnout tuner do manual režimu bez gainu

`RtlTcpDevice.cpp:31` odmítá kombinaci `agc_enabled=true` a explicitního `gain_db`, ale dovolí `agc_enabled=false` s `gain_db=nullopt`. `configureClient()` pak pošle rtl_tcp command `0x03` s hodnotou `1` (manual tuner gain), ale command `0x04` s hodnotou gainu vynechá. Výsledný tuner gain proto není z konfigurace určen. Jediné `agc_enabled` navíc řídí zároveň tuner AGC i RTL AGC (`RtlTcpDevice.cpp:150–151`), přestože jde v protokolu o dvě různá nastavení.

Testy ověřují AGC zapnuté bez manual gainu a samotný protokolový klient s manual gainem. Neověřují adapter s AGC vypnutým a gainem chybějícím, ani samostatné nastavení obou AGC režimů.

Doporučení: buď vyžadovat explicitní gain při vypnutém tuner AGC, nebo definovat bezpečnou výchozí hodnotu; samostatně popsat či oddělit tuner AGC a RTL AGC. Přidat testy pro přípustné a odmítnuté kombinace. V tomto auditu nebyla konfigurace změněna.

### MEDIUM — overrun je vždy reportován jako false, ačkoli není měřen

`RtlTcpDevice.cpp:288` vždy nastaví `SampleBlock::overrun=false`. Klient nemá v datovém bloku žádnou informaci o overrunu a adapter žádnou ztrátu nebo přetečení neměří. Spotřebitel tak může `false` interpretovat jako potvrzení bezeztrátového příjmu.

Doporučení: definovat význam `overrun` jako „zjištěný overrun“ a zdokumentovat neznámý stav, nebo změnit API tak, aby rozlišovalo `unknown` od `false`. Neslibovat bezeztrátový stream.

### MEDIUM — adapter není součástí Android JNI knihovny

Android CMake vytváří `openadsb_rtl_tcp_device` jako target přes podadresář `sdr`, ale `openadsb_native` linkuje jen `openadsb_core` a `openadsb_sdr_api` (`app/src/main/cpp/CMakeLists.txt:7`). NDK JNI build tedy neobsahuje ani netestuje `RtlTcpDevice`; Kotlin nemá jeho API. To odpovídá aktuálnímu tvrzení, že Android nemá živý SDR příjem, ale brání označit adapter za Android backend.

Doporučení: až po opravě portable compile chyby přidat worker/service integraci a explicitní adapter/API test. Nepřidávat direct USB podporu bez samostatného licenčního a lifecycle rozhodnutí.

### MEDIUM — přenositelnost CMake thread dependency není ověřená

`RtlTcpDevice` používá `std::mutex`, ale `openadsb_rtl_tcp_device` v `sdr/CMakeLists.txt` nedeklaruje `Threads::Threads`. `find_package(Threads REQUIRED)` a link jsou pouze v test targetu v `core/CMakeLists.txt`. Windows sestavení prošlo; Linux/macOS nebyly spuštěny. Nelze proto potvrdit, že downstream consumer adapteru získá potřebné thread flags na všech podporovaných toolchainech.

Doporučení: prověřit, zda adapter target má exportovat `Threads::Threads`, a ověřit link konzumenta s testy vypnutými na Linuxu/macOS. Není zde označeno jako reprodukovaná chyba.

### LOW — timeout připojení nepokrývá synchronní DNS lookup

`Client::connect()` zavolá `getaddrinfo()` před vytvořením deadline pro TCP connect/header. `header_timeout` tedy neomezuje dobu DNS lookupu. Výchozí endpoint je loopback; explicitně zadaný vzdálený hostname může blokovat volajícího déle. `open()` a `start()` jsou synchronní operace.

Doporučení: volat lifecycle z worker threadu (zejména před UI integrací) a případně omezit endpoint na IP adresu nebo řešit DNS timeout. V tomto auditu nebylo nic měněno.

### LOW — starší dokumentace má aktuálně protichůdné formulace

- `ARCHITECTURE.md:12` stále říká, že neexistuje žádná backend implementace; nyní existuje `RtlTcpDevice` pro externí rtl_tcp transport. Nejde o přímý USB backend.
- `SDR_COMPATIBILITY_MATRIX.md` obsahuje starší řádky „No backend source exists“ a backend-build `NOT RUN`, přestože pozdější Etapa 2.0 dodatek zaznamenává Windows adapter build/test.
- `SDR_BACKEND_REPORT.md` obsahuje historické „CTest NOT RUN“, následované Etapa 2.0 aktualizací s úspěšným CTestem, bez výrazného označení staršího textu jako historického.
- `ETAPA_2_0_BUILD_VERIFICATION.md` popisuje historické build adresáře v pomocné složce. Ty byly následně odstraněny a cleanup je zaznamenán v `ETAPA_2_0_FOLDER_CLEANUP_REPORT.md`.

Doporučení: v následné dokumentační změně sjednotit aktuální a historické stavy a výslovně odlišit externí TCP transport od direct USB/hardware podpory. V tomto auditu nebyla dokumentace upravena.

## Kontrola implementace a testů

- Připojení: klient čte 12bajtovou `RTL0` hlavičku, parsuje dva big-endian tuner údaje; loopback test ověřuje rozdělené TCP zápisy a chybnou/neúplnou hlavičku.
- Frekvence/vzorkování: adapter omezuje frekvenci na 32bit protokolový rozsah a vyžaduje nenulovou frekvenci i sample rate. Loopback ověřil command bytes pro 1090 MHz a 2 MS/s. rtl_tcp neposkytuje ACK, takže success znamená úspěšné odeslání příkazů, ne potvrzené naladění hardwaru.
- Gain/AGC: command serialization klienta má test pro manual gain; adapter má test AGC režimu. Nedostatečné kombinace a dvoukanálová AGC sémantika jsou popsány výše.
- IQ/paměť: klient vrací celé I/Q dvojice a zachovává osamocený byte mezi čteními; limity jsou 2–65536 sudých bajtů. Adapter přijímá nejvýše 32768 komplexních vzorků na čtení, tedy 64 KiB U8 IQ, s 100ms read timeoutem. Převod je `(u8 - 128) / 128`, I pak Q.
- Zastavení/threads: `requestStop()` je atomický a čtení čeká v nejvýše 50ms select slice; adapter používá I/O mutex. Windows loopback test skutečně ověřil zrušení čekajícího čtení a opětovné připojení po odpojení serveru.
- Čas: timestamp je hostitelský `steady_clock` po příjmu bloku, nikoli timestamp od SDR ani přesný sample-clock. `overrun` se nezjišťuje.
- Testovací data: CTest fixture je reálný veřejný IQ záznam s BSD-3-Clause oznámením. Další adapter-to-core test generuje syntetický Mode S IQ; není to hardware test.

## Skutečné kontroly

| Kontrola | Status | Výsledek |
|---|---|---|
| Windows CMake configure | PASS | `cmake -S . -B build-windows-etapa-1-9 -DBUILD_TESTING=ON`, exit 0 |
| Windows Release build | PASS | `cmake --build build-windows-etapa-1-9 --config Release --parallel 1`, exit 0; core, klient, adapter, probe a test executable sestaveny |
| Windows CTest | PASS | `ctest --test-dir build-windows-etapa-1-9 -C Release --output-on-failure --verbose`, exit 0, 3/3 testy |
| Fixture replay | PASS | 356868 samples; 728 preamble candidates; 207 candidate frames; 142 CRC-valid DF17; 142 decoded messages; 1 tracked aircraft |
| Android NDK CMake configure | PASS | NDK 27.0.12077973, CMake 3.22.1, arm64-v8a/API 26, exit 0 |
| Android CMake all-target build | FAIL | exit 1, `RtlTcpClient.cpp:228`, `IPPROTO_TCP` undeclared |
| Android JNI target `openadsb_native` | PASS | CMake target build exit 0; `libopenadsb_native.so` vznikla, ale adapter není link dependency |
| Android Gradle APK/JVM/lint/instrumentation | NOT RUN | `gradlew.bat` chybí a `gradle` není dostupný; ADB 37.0.3 nehlásí připojené zařízení |
| Linux CMake/CTest | NOT RUN | lokální Linux host není dostupný; workflow matrix nebyla pro audit spuštěna |
| macOS CMake/CTest | NOT RUN | lokální macOS host není dostupný; workflow matrix nebyla pro audit spuštěna |
| Qt desktop build | NOT RUN | `qmake` není dostupný |
| Fyzický RTL-SDR/rtl_tcp hardware | NOT RUN | loopback fake server není hardware; fyzické zařízení nebylo připojeno |
| `scripts/check-licenses.sh` | PASS | exit 0; MIT a BSD-3-Clause fixture notices ověřeny |
| `git diff --check` | PASS | exit 0; Git vypsal pouze upozornění na LF/CRLF konverzi pracovních souborů |

## Licence, závislosti a security

- `LICENSE`, `LICENSES.md` a BSD-3-Clause fixture notice nemají diff; `scripts/check-licenses.sh` prošel.
- Etapa 2.0 přidala vlastní C++ adapter a CMake wiring. Nebyl nalezen nový externí runtime/SDK dependency, přidaný GPL/AGPL source ani proprietární SDK. Windows linkuje systémový `ws2_32`; test target používá platformní `Threads`.
- rtl_tcp proces není v projektu přibalen ani spouštěn. Oddělený proces sám o sobě není právním závěrem o distribuci.
- Výchozí adresa je `127.0.0.1:1234`; explicitní vzdálená adresa je možná. Protokol nemá autentizaci ani šifrování, takže vzdálený server vyžaduje síťové posouzení.
- Adapter není označen jako direct USB ani hardware-verified. Loopback tests a syntetický IQ test nejsou hardware důkaz.

## Git a stav změn

- Branch: `develop`; HEAD: `bdc2133`.
- Necommitnuté změny z Etapy 2.0 zůstaly zachované; audit přidal pouze `ETAPA_2_1_AUDIT_REPORT.md`.
- Android build outputs jsou v ignorovaném `build-windows-etapa-1-9/android-native-audit`; neobsahují zdrojovou kopii projektu.
- Žádný commit, push, branch switch, instalace ani licence acceptance nebyly provedeny.

## Doporučené pořadí dalších kroků

1. Opravit POSIX deklaraci `IPPROTO_TCP` a spustit CMake/CTest na Windows, Linuxu a macOS i Android NDK all-target build.
2. Definovat AGC/gain contract; odmítat `AGC=false` bez manual gainu nebo stanovit explicitní výchozí gain. Doplnit adapter-level testy pro všechny AGC/gain kombinace.
3. Upřesnit overrun metadata a link dependency pro C++ threads; ověřit downstream consumers na POSIX.
4. Aktualizovat `ARCHITECTURE.md`, SDR status dokumenty a historické test-report formulace.
5. Až poté integrovat adapter do receiver worker/service; teprve samostatný test s fyzickým RTL-SDR může potvrdit hardware podporu.
6. Gradle wrapper/tooling a Android device test řešit samostatně; neoznačovat direct JNI build za APK build.