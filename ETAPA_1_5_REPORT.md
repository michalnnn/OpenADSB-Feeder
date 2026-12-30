# OpenADSB Feeder – Etapa 1.5: Oprava C++ testů a ověření Windows buildu

## Výsledek

- **IMPLEMENTED** – opraven testovací generátor parity DF17 a CPR regresní testy nyní pokrývají časovou volbu even i odd rámce.
- **BUILD VERIFIED** – úplný Release x64 CMake build přes MSVC skončil s návratovým kódem 0.
- **TESTED** – všech 1/1 registrovaných CTest testů prošlo. Test provedl skutečný replay fixture `modes1.bin` přes OpenADSB C++ receiver pipeline.
- **NOT RUN** – RTL-SDR hardware, Qt desktop, Android build/testy a Linux/macOS buildy.

Pro Windows C++ core a CTest nezůstala blokace. Úspěšný replay není označen jako **HARDWARE VERIFIED**.

## Prostředí

| Komponenta | Zjištěná verze nebo konfigurace |
|---|---|
| Windows host | `Microsoft Windows [Version 10.0.26300.10253]` (`cmd /c ver`). Dotaz `Get-ComputerInfo` nebyl dostupný kvůli odepřenému přístupu k CIM. |
| Visual Studio | Community, generátor `Visual Studio 18 2026` |
| MSVC | Compiler `19.52.37032.0`, x64; instalační adresář toolsetu `14.52.37025` |
| MSBuild | `18.13.2-1.26607.2+b9476667e` |
| Windows SDK | CMake vybral `10.0.26100.0`; target hostu `10.0.26300` |
| CMake | `4.3.1-msvc1` |
| CTest | `4.3.1-msvc1` |
| Git | `2.56.1.windows.2` |
| Generator / platform / konfigurace | Visual Studio 18 2026 / x64 / Release |
| C++ / CMake volby | C++17, `BUILD_TESTING=ON`, `OPENADSB_BUILD_QT_DESKTOP=OFF` |

MSVC kompilaci potvrzuje příkaz z verbose buildu v umístění
`VC\Tools\MSVC\14.52.37025\bin\HostX64\x64\CL.exe` s volbou `/std:c++17`.

## Diagnostika původních 10 selhání

| Původní kontroly | Skutečná příčina | Oprava / ověření |
|---|---|---|
| 1–2. Metric altitude je přijata; M bit se nehlásí jako Q-bitová výška ve stopách | Mutátor testovacího rámce skládal parity z CRC syndromu celých 14 bajtů včetně nulových parity bajtů. Tím do výpočtu přidal dalších 24 nulových bitů a vytvořil neplatný DF17 rámec. `decodeDf17` jej správně odmítl, takže test nemohl ověřit metriku. | `addValidDf17Parity` nyní počítá z prvních 11 datových bajtů a vkládá 24bitový zbytek. M bit je v testu nastaven na správném místě: bit 6 12bitového altitude code odpovídá `frame[5]` bitu 2. Kontroly nyní procházejí bez změny produkčního dekodéru. |
| 3–7. TC19: nulový/rezervovaný rozdíl nadmořské výšky, subtype 2 a 4, nepodporovaný subtype | Stejná chyba v generátoru parity po modifikaci zprávy. Pole subtype, dAlt a rychlost byla upravena, ale výsledný rámec měl neplatnou CRC; zpráva se proto nedostala k dekódování těchto polí. | Opravená testovací parita nyní vytváří validní rámy. Všechny původní TC19 kontroly prošly; produkční decoder ani tracker nebylo třeba měnit. |
| 8–10. CPR latitude, longitude a poloha trackeru | Test měl even frame v čase 1000 ms a odd frame v čase 1500 ms, ale čekal souřadnice vypočtené z even frame. Podle protokolu se použije novější parity frame, tedy odd. Změna dekodéru by byla chybná. | Ponechal jsem původní časové značky a doplnil očekávané souřadnice odd řešení. Navíc jsem přidal regresní kontrolu s even rámcem označeným jako novější, která ověřuje publikované souřadnice `52.2572021484375, 3.91937255859375`. Tracker nyní kontroluje pozici z novějšího odd rámce. |

Referenční výpočet a volba novějšího rámce odpovídají [The 1090 MHz Riddle – airborne position](https://mode-s.org/1090mhz/content/ads-b/3-airborne-position.html) a [ADS-B Decoding Guide](https://raw.githubusercontent.com/lyusupov/ADSB-Out/master/documents/adsb-decode-guide.pdf). Vektory jsou stejné publikované DF17 zprávy; pro novější even rámec Riddle uvádí pozici `52.2572021484375, 3.91937255859375`. Odd řešení vychází `52.26578017412606, 3.93891252790179`.

## Provedené opravy

1. Testovací helper už nepoužívá 112bitový CRC syndrome s nulovou parity oblastí jako zdroj paritních bajtů. Počítá CRC datového pole DF17 o 88 bitech a výsledek vloží na bajty 11–13.
2. CPR test nyní samostatně ověřuje obě časové větve: původní pár s novějším odd rámcem a další pár s novějším even rámcem. Očekávání odpovídají publikovanému algoritmu.
3. Rozhraní ani algoritmy produkčního dekodéru, CPR a trackeru se neměnily; selhání pocházela z konstrukce testovacích dat a rozporu času s referenčním očekáváním.

## Příkazy a skutečné výsledky

Použité cesty jsou z Visual Studio CMake instalace, protože `cmake` a `ctest` nejsou v běžném PATH.

```powershell
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' -S . -B build-windows -G 'Visual Studio 18 2026' -A x64 -DBUILD_TESTING=ON -DOPENADSB_BUILD_QT_DESKTOP=OFF
```

**PASS**, návratový kód 0. CMake znovu nakonfiguroval `build-windows` a vybral Windows SDK `10.0.26100.0`.

```powershell
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' --build build-windows --config Release --target ALL_BUILD
```

**PASS**, návratový kód 0. Vytvořeny/aktualizovány `openadsb_core.lib` a `openadsb_core_tests.exe`; build skončil bez chyb.

```powershell
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe' --test-dir build-windows -C Release --output-on-failure
```

**PASS**, návratový kód 0, `1/1` testů prošlo.

```powershell
& 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe' --test-dir build-windows -C Release --verbose
```

**PASS**, návratový kód 0, `1/1` testů prošlo. Verbose běh spustil projektový `openadsb_core_tests.exe` a vypsal:

```text
modes1.bin: accepted_iq_blocks=11 processed_iq_samples=356868 preamble_candidates=728 candidate_frames=207 crc_valid_df17_frames=142 decoded_messages=142 unique_icao=1 tracked_aircraft=1
All core tests passed
100% tests passed, 0 tests failed out of 1
```

Byl také proveden jeden mezikrok po opravě CRC helperu: build prošel a CTest z původních 10 chyb hlásil už jen 3 CPR očekávání. Po opravě CPR testovacího očekávání následovaly výše uvedené úplné configure, build a oba CTest běhy, všechny s návratovým kódem 0.

První CTest volání bez `-C Release` u Visual Studio multi-config buildu oznámilo, že konfigurace chybí; test nebyl spuštěn. Následující příkazy výše proto explicitně používají `-C Release`. První pokus o úplný build s `--parallel` nevrátil výsledek v příkazové relaci a byl přerušen. Úplný `ALL_BUILD` byl následně spuštěn znovu bez `--parallel` a prošel.

Závěrečný `git diff --check` skončil s návratovým kódem 0. Git vypsal upozornění na převod LF/CRLF u již změněných souborů v pracovním stromu; žádné whitespace chyby nebyly nalezeny. Kontrolou koncových mezer prošly také oba soubory změněné v této etapě.

## Ověřené hodnoty ADS-B

V rámci úspěšného CTest běhu prošly mimo jiné existující kontroly nezávislých zpráv:

- DF17 callsign `KLM1023` a nulové CRC syndrome publikovaného vektoru;
- airborne Q-bit altitude `38000 ft`;
- airborne CPR s even rámcem novějším: `52.2572021484375°, 3.91937255859375°`;
- airborne CPR s odd rámcem novějším: `52.26578017412606°, 3.93891252790179°`;
- TC19 subtype 1: `159.20 kt`, track `182.88°`, vertical rate `−832 ft/min`, GNSS/baro rozdíl `+550 ft`;
- povrchový CPR pár, southern-hemisphere povrchový CPR regresní vektor, validace stáří páru a tracker.

## IQ fixture a licence

- Soubor `tests/core/fixtures/dump1090-modes1.bin`: **713,736 bajtů**, SHA-256 `3A33E16025DA8669149C780075950B4E908CA036EA21F9583C113F60D5FB3094`.
- Replay proběhl z testovacího programu OpenADSB přes jeho IQ receiver pipeline; nešlo o pomocný skript.
- Počítadla: 11 přijatých IQ bloků, 356,868 zpracovaných vzorků, 728 kandidátů preambule, 207 kandidátních rámců, 142 CRC-validních DF17 rámců, 142 dekódovaných zpráv, 1 unikátní ICAO adresa a 1 sledované letadlo.
- MIT `LICENSE` nebyl změněn (`git diff --exit-code -- LICENSE` skončil 0).
- BSD-3-Clause oznámení fixture zůstává v `tests/core/fixtures/NOTICE.md` a celý text licence v `tests/core/fixtures/BSD-3-Clause-LICENSE.txt`. Hash fixture souhlasí s oznámením.

## Změněné soubory v této etapě

- `tests/core/station_location_tests.cpp` – správné sestavení syntetické DF17 parity a CPR testy obou časově novějších rámců.
- `ETAPA_1_5_REPORT.md` – tento report.

Pracovní strom již obsahoval další rozpracované změny z předchozích etap; ty zůstaly zachovány. Existující `build-windows/` zůstal na místě a nebyl vyčištěn. V této etapě nebyl vytvořen commit ani proveden push.

## Zbývající omezení

- Qt desktop aplikace nebyla sestavena, protože konfigurace měla `OPENADSB_BUILD_QT_DESKTOP=OFF`.
- Android, Linux a macOS buildy nebyly spuštěny.
- Nebyl připojen RTL-SDR a nebyl ověřen RF příjem, USB přenos ani RTL-SDR Blog V4/R828D hardware.
- Replay ověřuje konkrétní zveřejněnou IQ nahrávku; nepokrývá kompletní prostor Mode S/ADS-B zpráv ani všechny podmínky živého příjmu.
- CTest registruje v této konfiguraci jeden testovací program; všechna jeho interní kontrolní tvrzení prošla.
