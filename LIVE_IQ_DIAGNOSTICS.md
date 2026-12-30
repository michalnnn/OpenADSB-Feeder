# Live IQ diagnostics – Etapa 1.9

## Rozhodnutí

Příčina nuly CRC-validních DF17 v dříve hlášeném rtl_tcp streamu **nebyla v tomto běhu určena**. Neexistoval raw capture ze stejného živého streamu a read-only kontrola nenašla zařízení VID 0BDA/PID 2838 ani poslouchající rtl_tcp na portu 1234. Při této evidenci by úprava PPM prahů byla hádání a mohla by poškodit úspěšný fixture replay.

## Evidence

### Předchozí live baseline od uživatele

| Metrika | Hodnota |
|---|---:|
| Délka | 5 s |
| Přijaté bloky | 2437 |
| Komplexní IQ vzorky | 9965568 |
| Preambule kandidáti | 148985 |
| Kandidátní okna rámce | 79864 |
| CRC-validní DF17 | 0 |
| Dekódované zprávy | 0 |
| Sledovaná letadla | 0 |

2 MS/s po 5 s odpovídá 10000000 komplexním vzorkům. Hlášený počet 9965568 je tomuto přibližně blízko, ale rtl_tcp neposkytuje pořadová čísla nebo timestampy, takže počet nedokazuje bezztrátový přenos.

### Lokální raw fixture replay přes OpenADSB

| Metrika | Hodnota |
|---|---:|
| Přijaté bloky | 11 |
| Komplexní IQ vzorky | 356868 |
| Preambule kandidáti | 728 |
| Kandidátní okna rámce | 207 |
| CRC-validní DF17 | 142 |
| Dekódované zprávy | 142 |
| Sledovaná letadla | 1 |

Tento běh opravdu použil OpenADSB executable openadsb_rtl_tcp_probe a ReceiverPipeline. Nejde o napodobovací skript ani fake server. Vstupem byl veřejný fixture dump1090-modes1.bin s existujícím BSD-3-Clause notice.

Přibližná normalizace na milion komplexních vzorků dává:
- Fixture: 2040 preamble kandidátů, 580 kandidátních oken a 398 CRC-validních DF17.
- Live baseline: 14947 preamble kandidátů, 8014 kandidátních oken a 0 CRC-validních DF17.

To podporuje interpretaci, že live kandidátní čítače obsahují mnoho falešných pozic. Neříká to, zda pozice vznikají kvůli RF šumu/úrovni, časové synchronizaci, přebuzení, rušení, změně sample rate nebo jinému vstupnímu rozdílu.

## Co zkoumal audit

### U8 I/Q a kontinuita

rtl_tcp poskytuje nefrámovaný stream unsigned byte I,Q párů. Klient zachovává případný lichý byte mezi socket read operacemi a vrací pouze celé páry. Probe předává bloky do core a další sample index počítá z počtu přijatých komplexních vzorků. Při detekci disconnect resetuje návaznost pipeline. Live vstup v tomto běhu nebyl k dispozici, takže skutečný loss nebo pořadí nebylo možné nezávisle posoudit.

Core konvertuje byte hodnoty na přibližné reálné/imaginary hodnoty (byte − 128) / 128. Pořadí I/Q se nezaměňuje. Lokální fixture replay potvrzuje, že tato konverze neblokuje dekódování.

### Sample rate a časování

Core používá pevné 2 MS/s. Pro 0,5 µs Mode S pulsy tak připadá jeden komplexní sample na každý půlbitový slot. Detektor zkouší integer sample offsety, ale nesynchronizuje frakční posun pulsu vůči sampling hodinám. Syntetický IQ generátor umisťuje obdélníkové pulsy přesně do sample slotů; proto nepokrývá libovolnou fázi skutečného vysílání. Fixture projde, ale živý capture mohl mít jiné časování/kanálový tvar.

To je konkrétní zranitelnost stávajícího algoritmu, nikoli potvrzená příčina live selhání. Fix je třeba ověřit na uloženém raw streamu a zároveň znovu otestovat fixture.

### Prahy, AGC a amplituda

Preambule požaduje minimální výkon čtyř pevných pulsních sample pozic a průměr pulse power vůči průměru gap power. Data jsou slicována porovnáním výkonu dvou pevných půlbitových pozic; alespoň jedna musí překročit minimum. Absolutní prahy a poměr nejsou adaptivně odvozené od šumové podlahy.

Nízká úroveň může odstranit platné pulse pozice. Šum nebo přebuzení může vytvořit falešné pulsy a mnoho kandidátních oken. AGC může měnit úroveň během záznamu. Bez amplitudových statistik raw capture nemá žádná z těchto možností status potvrzené příčiny.

### Význam čítačů

- preamble_candidates: pozice splňující heuristic preamble kontrolu; nejsou deduplikované.
- candidate_frames: preamble následovaná 112 bity, kde každá dvojice splnila pouze základní výkonovou kontrolu.
- crc_valid_df17_frames: DF17 okna přijatá decodeDf17 po CRC validaci.
- decoded_messages: zprávy předané z core trackeru.
- tracked_aircraft: aktuální počet sledovaných ICAO adres.

Hodnoty candidate_frames proto nelze nazývat přijatými nebo platnými Mode S zprávami.

## Capture a replay, které jsou nyní k dispozici

Probe má explicitní live režim pouze na 127.0.0.1 a raw replay režim. Capture:

- zapisuje interleaved unsigned U8 I/Q;
- vyžaduje novou složku a nepřepisuje existující cestu;
- ukládá nejvýše 32 MiB;
- čte v blocích nejvýše 64 KiB;
- může zachytit přibližně 8,4 sekundy při 2 MS/s; pětisekundový capture se do limitu vejde;
- vedle samples.u8iq píše capture-info.txt.

Replay odmítá lichý počet bytů a soubory nad limitem 32 MiB a bloky streamuje do stejného ReceiverPipeline. Automatický fixture CTest prošel.

Až bude externí server běžet na localhost portu 1234, spusťte probe do unikátní složky, která ještě neexistuje:

    .\build-windows-etapa-1-9\core\Release\openadsb_rtl_tcp_probe.exe --connect-loopback 1234 5 --capture-dir .\captures\live-run-001

Pak přehrajte přesně uložený raw soubor:

    .\build-windows-etapa-1-9\core\Release\openadsb_rtl_tcp_probe.exe --replay-u8iq .\captures\live-run-001\samples.u8iq

Probe nastavuje střední frekvenci 1090000000 Hz a sample rate 2000000 Hz, aktivuje tuner AGC a RTL AGC. Server neposkytuje ACK, takže odeslání příkazů nepotvrzuje hardware konfiguraci. Capture directory musí být pokaždé nový název.

## Výsledky build/test

- CMake configure: PASS, Visual Studio 18 2026 generator.
- MSVC Release ALL_BUILD: PASS, exit code 0.
- Kompletní CTest: PASS, 3/3 testů.
- Manuální raw fixture replay executablem projektu: PASS, 142 CRC-validních DF17.
- Live hardware / capture: NOT RUN, v aktuálním běhu chyběl PnP device i server.
- Dopad na live dekódování: neověřeno; žádná změna algoritmu nebyla provedena.

## Další diagnostický krok

Nejprve získat krátký bounded capture z RTL-SDR V4L Lite a hned jej lokálně přehrát stejným core. Pokud live mode ani replay neobsahují CRC-validní zprávy, capture dovolí měřit U8 amplitudu, pulzní časování a false-positive vzory na stejných datech. Pokud replay zprávy dekóduje, problém je pravděpodobně ve srovnání live/replay stream continuity nebo v konfiguraci/čase live session. Teprve raw data dovolí rozhodnout a přidat cílený regresní test.

