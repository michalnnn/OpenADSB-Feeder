# OpenADSB Feeder – Etapa 1.9: live IQ demodulace

## Stav

**Živé dekódování zůstává nevyřešené.** V tomto běhu nebyl k dispozici RTL-SDR ani běžící externí rtl_tcp server, takže nebylo možné získat raw live IQ a určit skutečnou příčinu nulového CRC. Do demodulátoru jsem proto neměnil prahové hodnoty ani algoritmus bez důkazu.

| Požadavek | Stav | Důkaz / omezení |
|---|---|---|
| Audit U8 I/Q a návaznosti vzorků | IMPLEMENTED | Zdrojový audit konverze a indexování v probe i core; bez nového live capture |
| Omezený live capture a replay | IMPLEMENTED | Probe podporuje capture do nové složky, limit 32 MiB a replay přes ReceiverPipeline |
| Windows Release x64 C++ sestavení | BUILD VERIFIED | MSVC 19.52.37032, Windows SDK 10.0.26100.0, CMake 4.3.1; ALL_BUILD skončil exit code 0 |
| Kompletní CTest sada | TESTED | 3/3 testů prošly |
| Replay veřejného modes1.bin přes projektový probe | TESTED | 356868 vzorků, 142 CRC-validních DF17 a 1 sledované letadlo |
| Příjem z RTL-SDR V4L Lite v tomto běhu | NOT RUN / BLOCKED | Nebylo nalezeno zařízení VID 0BDA/PID 2838 ani poslouchající rtl_tcp na portu 1234 |
| Příčina dříve hlášených nulových live CRC | BLOCKED | Bez raw live IQ nelze odlišit časování, úroveň signálu, overload, AGC, rušení, formát nebo ztrátu vzorků |
| Změna DSP algoritmu | BLOCKED | Nebyl nalezen dostatečný důkaz pro bezpečnou opravu |
| Produkční SDR backend | PLANNED | Probe zůstává diagnostický nástroj |

## Převzaté live výsledky

Následující hodnoty pocházejí z uživatelem poskytnutého dřívějšího běhu, nikoli z tohoto stroje během Etapy 1.9:

- 5 sekund; 9965568 komplexních vzorků; 2437 bloků
- 148985 kandidátů preambule
- 79864 kandidátních oken rámce
- 0 CRC-validních DF17, 0 dekódovaných zpráv a 0 sledovaných letadel

Počet vzorků je blízko nominálním 10 milionům při 2 MS/s. Protokol rtl_tcp však neposkytuje sequence number ani časové značky, takže tato čísla sama nepotvrzují, že během přenosu nedošlo ke ztrátě.

## Zjištění v signálové cestě

- Vstup core je interleaved unsigned 8-bit I,Q. Konverze používá hodnotu minus 128 a škálu 1/128; 128 se mapuje na nulu, 255 na 127/128 a 0 na -1. Pořadí I/Q se zachovává.
- Demodulátor předpokládá přesně 2 MS/s, tedy dva komplexní vzorky na mikrosekundu a jeden vzorek na 0,5 µs slot. Neprovádí odhad ani korekci frakčního časového posunu.
- Preambule se zkouší na každém celočíselném sample offsetu. Detektor kontroluje čtyři pevné pulse sloty a jejich průměrný výkon proti průměru dvanácti gap slotů.
- PPM slicer porovnává výkon dvou pevných vzorků každého bitu a požaduje, aby aspoň jeden překročil pevný výkonový práh. Nejde o adaptivní časovou synchronizaci ani matched filter.
- Syntetický DF17 generátor vytváří ideální vzorek zarovnaný na 0,5 µs sloty s konstantní amplitudou. Úspěch tohoto testu proto neprokazuje toleranci na reálný fázový posun, kanálový šum nebo AGC.
- Veřejný IQ fixture je skutečný raw záznam a stejný core jej úspěšně dekóduje. To potvrzuje cestu U8 IQ → demodulátor → CRC pro tento záznam, nikoli pro živý tuner.
- Ve živém streamu by vyšší počet kandidátů při nule CRC odpovídal mnoha falešným detekcím, ale bez vzorků není možné rozhodnout, zda jsou příčinou šum/úroveň signálu, časování detektoru nebo jiný problém.

### Co počítají čítače

- preamble_candidates: každý sample offset, který splní heuristiku čtyř pulse slotů a poměru pulse/gap. Kandidáti nejsou deduplikováni.
- candidate_frames: okna po rozpoznané preambuli, u nichž všech 112 bitů prošlo základní výkonovou kontrolou. Počet neznamená platné Mode S ani DF17 rámce.
- crc_valid_df17_frames: pouze zprávy, které prošly decodeDf17, včetně CRC/DF17 validace.
- decoded_messages: zprávy vrácené ReceiverPipeline, tedy v tomto demodulátoru CRC-validní DF17.
- tracked_aircraft: počet aktuálně agregovaných adres v trackeru.

Při srovnání na milion komplexních vzorků: fixture měl přibližně 2040 kandidátů preambule, 580 kandidátních oken a 398 CRC-validních DF17. Dříve nahlášený live běh měl přibližně 14947 kandidátů preambule a 8014 kandidátních oken a žádný CRC-validní DF17. Rozdíl ukazuje, že tyto kandidátní čítače nejsou srovnatelným počtem skutečných zpráv; bez raw capture neurčují příčinu.

## Provedené změny

- sdr/tools/rtl_tcp_probe.cpp: přidán raw U8 I/Q replay příkaz nad stejným ReceiverPipeline; live probe může volitelně zapisovat capture do nově vytvořené složky. Capture je omezen na 32 MiB, čte nejvýše po 64 KiB, nezapisuje do existující složky a při dosažení limitu skončí s příznakem limitu.
- core/CMakeLists.txt: přidán CTest openadsb_rtl_tcp_probe_fixture, který spouští projektový probe proti existujícímu dump1090-modes1.bin.
- ETAPA_1_9_REPORT.md, ETAPA_1_9_COMPLETION_MATRIX.md, LIVE_IQ_DIAGNOSTICS.md: dokumentace výsledků této etapy.

Replay odmítá soubor s lichým počtem bajtů, soubor větší než 32 MiB a chybu čtení. Capture zachovává raw interleaved U8 I/Q a zapisuje capture-info.txt s formátem, frekvencí, sample rate a počtem bajtů/vzorků. Probe sám nespouští ani neinstaluje rtl_tcp.

## Skutečné příkazy a výsledky

Použitý CMake: CMake 4.3.1 z Visual Studio 18 Community. Nalezený compiler: MSVC 19.52.37032; Windows SDK 10.0.26100.0.

1. První příkaz cmake --build build-windows --config Release --target ALL_BUILD skončil exit code 1, protože cmake není v PATH. Po použití úplné cesty k Visual Studio CMake skončil pokus o původní build-windows chybou zastaralého cache, které odkazuje na neexistující původní adresář C:\Users\uzivatel\Documents\apka na sdr flyghradar24. Tento adresář ani jeho build data jsem neměnil.
2. Nová konfigurace v izolovaném adresáři:

    & 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' -S . -B build-windows-etapa-1-9 -G 'Visual Studio 18 2026' -DBUILD_TESTING=ON

    PASS — configure/generate dokončeny; CMake našel MSVC a Windows SDK. První pokus ve výchozím sandboxu skončil zákazem zápisu do CMakeFiles/pkgRedirects; stejný příkaz byl po povolení zápisu úspěšný.
3. Release build:

    & 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' --build build-windows-etapa-1-9 --config Release --target ALL_BUILD

    PASS — exit code 0; sestaveny openadsb_core, openadsb_rtl_tcp_client, openadsb_rtl_tcp_probe, openadsb_core_tests a openadsb_rtl_tcp_tests.
4. Kompletní CTest:

    & 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe' --test-dir build-windows-etapa-1-9 -C Release --output-on-failure --verbose

    PASS — 3/3; openadsb_core_tests, openadsb_rtl_tcp_tests a openadsb_rtl_tcp_probe_fixture.
5. Projektový replay fixture:

    & '.\build-windows-etapa-1-9\core\Release\openadsb_rtl_tcp_probe.exe' --replay-u8iq '.\tests\core\fixtures\dump1090-modes1.bin'

    PASS — accepted_iq_blocks=11, processed_iq_samples=356868, preamble_candidates=728, candidate_frames=207, crc_valid_df17_frames=142, decoded_messages=142, tracked_aircraft=1.
6. Kontrola whitespace:

    git diff --check

    PASS — bez whitespace chyb; Git vypsal pouze upozornění na převod LF/CRLF u již změněných souborů. Vlastní kontrola trailing whitespace u obou C++ souborů a tří reportů byla čistá.

První CTest pokus v omezeném sandboxu nemohl vytvořit CTest LastTest.log; stejný test byl následně spuštěn s povoleným zápisem do izolovaného build adresáře a prošel. Původní zastaralý build-windows nebyl přepsán.

## Hardware a licence

Read-only kontrola v tomto běhu vrátila NO_MATCHING_PNP_DEVICE pro VID 0BDA/PID 2838. Nebyl nalezen poslouchající rtl_tcp na portu 1234. Live capture a hardware replay proto mají stav NOT RUN / BLOCKED. Dřívější uživatelem nahlášené ověření RTL-SDR Blog V4L zůstává informací od uživatele, nikoli ověřením tohoto běhu.

Projektový MIT LICENSE nebyl změněn. Existující BSD-3-Clause notice a licence pro IQ fixture zůstaly zachované. Nebyla přidána knihovna, SDK, DLL, EXE ani GPL/AGPL kód.

## Přesný další krok

Po připojení RTL-SDR a spuštění kompatibilního externího rtl_tcp procesu svázaného na loopbacku spusťte probe nad novou, dosud neexistující složkou:

    .\build-windows-etapa-1-9\core\Release\openadsb_rtl_tcp_probe.exe --connect-loopback 1234 5 --capture-dir .\captures\live-run-001

Potom přehrajte uložený raw záznam stejným core:

    .\build-windows-etapa-1-9\core\Release\openadsb_rtl_tcp_probe.exe --replay-u8iq .\captures\live-run-001\samples.u8iq

Zvolte unikátní název složky; probe existující složku odmítne. Live capture zůstává omezený na 32 MiB. Výsledek replay dovolí porovnat přesně stejná uložená data s live čítači a teprve potom určit, zda je potřeba opravit vstup, časování/PPM detekci, nebo parametry RF.





