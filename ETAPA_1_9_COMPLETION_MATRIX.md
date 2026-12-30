# OpenADSB Feeder – Etapa 1.9 completion matrix

| Oblast | Stav | Ověření / výsledek |
|---|---|---|
| Audit U8 I/Q konverze a pořadí bajtů | IMPLEMENTED | Core převádí interleaved unsigned I,Q na hodnoty v přibližném rozsahu [-1, 1); fixture replay potvrdil zpracování |
| Kontinuita sample indexů v probe | IMPLEMENTED | Probe posouvá index o počet celých komplexních vzorků přijatého bloku; při disconnect resetuje stream |
| Předpoklad sample rate | IMPLEMENTED | Core výslovně předpokládá 2 MS/s; probe posílá 2 MS/s command |
| Preambule a PPM algoritmus auditován | IMPLEMENTED | Zjištěno pevné sample slotování a výkonové prahy; žádná změna algoritmu bez capture důkazu |
| Počítadla kandidátů interpretována | IMPLEMENTED | Preamble counter počítá heuristické pozice; frame counter není CRC-validní počet |
| Bounded live IQ capture | IMPLEMENTED | Opt-in capture do nové složky, raw U8 I/Q, limit 32 MiB, maximální blok 64 KiB |
| Raw IQ replay přes společný core | IMPLEMENTED | Probe replay používá ReceiverPipeline a stejný demodulátor/tracker |
| Projektový replay proti modes1.bin | TESTED | 11 bloků, 356868 vzorků, 728 preamble kandidátů, 207 candidate frames, 142 CRC-valid DF17, 142 zpráv, 1 aircraft |
| Windows konfigurace CMake | BUILD VERIFIED | VS 18 2026 generator; MSVC 19.52.37032; Windows SDK 10.0.26100.0 |
| Windows Release ALL_BUILD | BUILD VERIFIED | Exit code 0; všech pět C++ knihoven/executable cílů sestaveno |
| CTest openadsb_core_tests | TESTED | PASS |
| CTest openadsb_rtl_tcp_tests | TESTED | PASS |
| CTest openadsb_rtl_tcp_probe_fixture | TESTED | PASS |
| Kompletní CTest sada | TESTED | 3/3 testů prošly |
| Živý rtl_tcp capture v aktuálním běhu | NOT RUN | Nebyl dostupný poslouchající server |
| Přítomnost fyzického RTL-SDR | BLOCKED | PnP kontrola nenašla VID 0BDA/PID 2838 |
| CRC dekódování dříve hlášeného live streamu | NOT RUN | Dřívější hodnoty jsou uživatelem poskytnutý baseline; capture se nyní nereprodukoval |
| Skutečná příčina 0 CRC z live streamu | BLOCKED | Bez uloženého raw IQ nelze potvrdit timing, RF level, AGC, overload, rušení, pořadí nebo drop |
| Oprava DSP algoritmu | NOT IMPLEMENTED | Nebyla prokázána softwarová vada, která by opravňovala změnu |
| Frakční sample timing regression testy | PLANNED | Současný syntetický modulátor je přesně zarovnaný; reálný raw live stream chybí |
| Live noise/weak-signal testy | PLANNED | Vyžadují raw stream nebo zdokumentované waveform test vectors |
| Produkční RTL-SDR backend / UI lifecycle | PLANNED | Probe není ISdrDevice a neprovádí hardware discovery |
| MIT a fixture licence | IMPLEMENTED | MIT soubor a BSD-3-Clause fixture notice nebyly změněny |
| HARDWARE VERIFIED | NOT RUN | Žádné skutečné zařízení nebylo dostupné v tomto běhu |
| Publikace změn | NOT RUN | Nic nebylo commitnuto ani pushnuto |

## Výsledek etapy

Etapa 1.9 je **částečně dokončena**. Bounded capture/replay a lokální C++ ověření jsou implementované a otestované. Živý dekódovací problém zůstává otevřený, protože během tohoto běhu nebylo možné zachytit IQ z fyzického přijímače. Po získání capture lze stejným probe určit, zda stream selhává už v signálové cestě, nebo jde o RF podmínky.


