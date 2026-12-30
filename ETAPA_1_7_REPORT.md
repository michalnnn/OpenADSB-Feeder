# Etapa 1.7 – RTL-SDR V4/V4L Lite: audit a stav

## Shrnutí

Projekt obsahuje abstraktní SDR API a testovací fake, ale žádný produkční RTL-SDR backend. C++ core zpracovává unsigned 8-bit IQ z veřejného fixture `dump1090-modes1.bin`; to ověřuje replay cestu a dekodér, nikoli RTL-SDR hardware ani uživatelův přijímač.

Uživatel oznámil úspěšný stream a příjem Mode S rámců z RTL-SDR Blog V4L Lite pomocí oficiálních Windows nástrojů `rtl_test.exe` a `rtl_adsb.exe` na WinUSB (VID `0BDA`, PID `2838`). Tento výsledek je **HARDWARE VERIFIED (uživatelem hlášeno, nástroji výrobce)**. OpenADSB v tomto běhu zařízení neovládal; CRC konkrétních zachycených rámců ani jejich dekódované hodnoty nebyly nezávisle ověřeny.

Přímé propojení s RTL-SDR knihovnou je pro MIT distribuci **BLOCKED** do licenčního rozhodnutí: upstream Osmocom i RTL-SDR Blog knihovna jsou GPL-2.0. Kandidátem k dalšímu posouzení je externí, uživatelem instalovaný `rtl_tcp` proces s nově napsaným klientem. Klient ani protokolová vrstva zatím implementovány nejsou a oddělení samo o sobě není právním stanoviskem.

## Audit projektu

| Oblast | Stav | Zjištění |
|---|---|---|
| Git | `develop` | Potvrzeno `git branch --show-current`. Rozsáhlý dřívější pracovní strom byl zachován; nebyl reset, clean, stash, commit ani push. |
| SDR API | `IMPLEMENTED` | `ISdrBackend` / `ISdrDevice` v `sdr/include/openadsb/sdr/ISdrDevice.hpp`; kontrakt bez produkčního ovladače. |
| IQ vstup | `IMPLEMENTED` | Core převádí interleaved unsigned 8-bit I/Q na komplexní float; demodulátor předpokládá 2 MS/s. |
| DF17/CRC, CPR, tracker | `IMPLEMENTED` | Core dekóduje DF17 s CRC, CPR polohu a aktualizuje tracker. Záznam uživatele spuštěn nebyl. |
| Fake SDR lifecycle | `IMPLEMENTED`, `TESTED` | Testy zahrnují invalid config, open/config/start, opakovaný start/stop, krátký poslední blok, vyčerpání, close a reopen. Neověřují odpojení USB ani zrušení blokovaného čtení. |
| Windows C++ core | `BUILD VERIFIED` | MSVC / Visual Studio 18.13.2, Release `ALL_BUILD` úspěšný. |
| CTest a replay | `TESTED` | Jeden registrovaný test `openadsb_core_tests` prošel; metriky níže. |
| Qt desktop | `NOT RUN` | `C:\Qt` neexistuje, PowerShell nenašel `qmake`/`qtpaths`; cache má `OPENADSB_BUILD_QT_DESKTOP=OFF`. |
| Android USB/SDR | `PLANNED`, `NOT RUN` | JNI dnes slouží smoke testu a validaci stanice, nikoli USB nebo IQ. Android build v této etapě spuštěn nebyl. |
| RTL-SDR hardware v OpenADSB | `BLOCKED` | Produkční backend chybí a přímá knihovnová cesta vyžaduje licenční rozhodnutí. |

### Technické poznámky

- `ReceiverPipeline` je stavový a není thread-safe. Vlastníkem musí být jedno přijímací vlákno, případně volající musí serializovat přístup.
- `SampleBlock` obsahuje `std::complex<float>`, zatímco `rtl_tcp` poskytuje unsigned 8-bit I/Q. Konverze musí být jednou na hranici adaptéru/pipeline.
- Demodulátor zachovává konec souvislého bloku a resetuje návaznost při skoku vzorkových indexů. Backend musí signalizovat overrun/gap a vynutit reset streamu.
- Čas v core vychází z epochy a sample indexu při předpokladu 2 MS/s; API nemá přímý hardware timestamp.
- Qt aplikace dnes přehrává raw U8 IQ soubor časovačem v UI vrstvě. Živý SDR backend chybí.
- `ReceiverService` je lifecycle placeholder. JNI nemá USB descriptor ani IQ entry point.

## Skutečné build/test výsledky

Příkazy spuštěné v PowerShellu v kořeni projektu:

```powershell
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' --build build-windows --config Release --target ALL_BUILD
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe' --test-dir build-windows -C Release --output-on-failure --verbose
```

Oba příkazy skončily exit kódem `0`. Skutečný výstup testu:

```text
modes1.bin: accepted_iq_blocks=11 processed_iq_samples=356868 preamble_candidates=728 candidate_frames=207 crc_valid_df17_frames=142 decoded_messages=142 unique_icao=1 tracked_aircraft=1
All core tests passed
100% tests passed, 0 tests failed out of 1
```

Jde o projektový C++ test/replay veřejného fixture, ne pomocný skript. Fixture není záznam uživatelova zařízení. Výsledek proto znamená `BUILD VERIFIED` pro core a test executable, `TESTED` pro CTest/replay; `HARDWARE VERIFIED` se vztahuje jen k uživatelem hlášeným vendor nástrojům.

Qt dostupnost byla ověřena dotazem PowerShellu na `qmake`, `qtpaths`, `qtpaths6` a `C:\Qt`; příkazy nebyly nalezeny a adresář neexistuje. V `build-windows/CMakeCache.txt` je `OPENADSB_BUILD_QT_DESKTOP:BOOL=OFF`. Qt build je tedy `NOT RUN`, nikoli neúspěšný.

## Licence

- Hlavní `LICENSE` zůstává MIT; v této etapě nebyl upraven.
- BSD-3-Clause upozornění a licence pro `tests/core/fixtures/dump1090-modes1.bin` zůstávají zachovány.
- Nebyla přidána knihovna, SDK, DLL ani EXE.
- Osmocom RTL-SDR i RTL-SDR Blog fork deklarují GPL-2.0. Podpora V4/V4L tato omezení nemění.
- SoapySDR má Boost Software License 1.0, ale SoapyRTLSDR závisí na GPL `librtlsdr`; MIT wrapper nezmění licenci transitive driveru.
- `rtl-sdr-rs` deklaruje MPL-2.0 a dokumentuje FD API, avšak README popisuje původ z GPL implementací. Původ/práva a V4L podpora zde nejsou vyřešeny; knihovna nebyla přidána.
- Podrobnosti a odkazy jsou v [SDR_LICENSE_AUDIT.md](SDR_LICENSE_AUDIT.md).

## Doporučení a otevřená rozhodnutí

1. Rozhodnout, zda je přijatelný externí, uživatelem instalovaný GPL `rtl_tcp` proces s nezávisle napsaným TCP klientem v MIT projektu. Před distribucí potvrdit hranici procesu a podmínky konkrétního nástroje.
2. Před živým adaptérem zpřesnit SDR API: schopnosti, chyby enumerace, timeout/cancellation blokujícího `readSamples` a vlastnictví zařízení.
3. Implementovat transportní klient a fake-server testy pro fragmentované greetingy, krátká čtení, odpojení, zrušení, příkazy, U8 pořadí a ztrátu dat.
4. Získat reprodukovatelný IQ capture z uživatelova V4L Lite a porovnat konkrétní DF17/CRC/callsign/polohy s nezávislými očekáváními.
5. Pak samostatně propojit worker s Qt a navrhnout Android USB permission/FD lifecycle. Ověřit každou platformu vlastními testy.

Uživatelské rozhodnutí je potřeba pro externí `rtl_tcp` architekturu či případné zahrnutí GPL komponenty. Bez tohoto rozhodnutí přímý linked backend zůstává `BLOCKED`.

