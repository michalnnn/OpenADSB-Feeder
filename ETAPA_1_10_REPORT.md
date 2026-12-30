# OpenADSB Feeder – Etapa 1.10: forensic analysis live RTL-SDR IQ

## Závěr

OpenADSB správně přehrál přesně dodaný live capture a znovu potvrdil 0 CRC-validních DF17. Rozbor kandidátů ukazuje, že detekce v tomto capture vypadají jako šumové falešné kandidáty: 79 635 candidate windows mají téměř rovnoměrné DF hodnoty, 49.958 % jedniček a CRC syndromy s rozložením blízkým náhodným 24bitovým zbytkům. Jejich typické pulse/gap ratio je těsně nad detekčním prahem.

**Datový výsledek je identifikován:** v předloženém souboru nebyl nalezen žádný čitelný DF17 rámec. **Příčina na RF straně není přesně určena.** Výsledky ukazují na chybějící nebo příliš slabý ADS-B signál vzhledem k šumovému pozadí, ale nedokazují, zda jde o anténu, okolní rušení, nastavení přijímače, okamžik bez provozu nebo jinou chybu zdroje. Není prokázána softwarová vada, a proto nebyl změněn demodulátor, CRC ani prahy.

## Stav

| Položka | Stav | Poznámka |
|---|---|---|
| Analýza celého live IQ souboru | IMPLEMENTED | Streamované měření; originál nebyl upraven |
| Porovnání live capture a známého fixture | TESTED | Oba prošly týmž OpenADSB probe a stejným instrumentovaným demodulačním pravidlem |
| Release x64 ALL_BUILD | BUILD VERIFIED | Spuštěn v tomto běhu; MSVC/Visual Studio sestavil všech pět C++ cílů |
| Kompletní CTest | TESTED | 3/3 testů PASS |
| Live replay v projektu | TESTED | 305 bloků, 9 965 568 vzorků, 0 CRC-validních DF17 |
| Fixture replay v projektu | TESTED | 11 bloků, 356 868 vzorků, 142 CRC-validních DF17 |
| Samostatné hardware ověření RTL-SDR | HARDWARE VERIFIED = NOT RUN | Původní capture je uživatelem poskytnutý; zařízení nebylo znovu připojeno ani testováno |
| Přesný RF root cause | BLOCKED | Raw IQ vypadá šumově, ale chybí nezávislé RF měření a časově souběžné potvrzení signálu |
| DSP změna / úprava thresholdů | NOT RUN | Žádná změna nebyla důkazem odůvodněna |
| Instalace závislostí / licenční změny | NOT RUN | Nic nebylo instalováno; MIT a BSD fixture notice zůstaly zachované |

## Vstupy a jejich integrita

Capture:

- Cesta: captures/live-rtl-sdr-20261230-01/samples.u8iq
- Velikost: 19 931 136 bytes = 9 965 568 komplexních U8 I/Q vzorků
- SHA-256: ACFDC854B4217E9DDBD740C570E2848B29D586A2CCF0FA39A0D2D7FE1D022F60
- capture-info.txt uvádí interleaved unsigned U8 I/Q, 2 000 000 S/s, 1 090 000 000 Hz, capture limit 33 554 432 bytes a limit nedosažený.
- Při 2 MS/s odpovídá počet vzorků 4.982784 s. Soubor ale nemá časové značky ani sample sequence metadata, takže z bajtů samotných nelze nezávisle potvrdit skutečné nastavení serveru.

Fixture:

- Skutečný soubor v tomto checkoutu je tests/core/fixtures/dump1090-modes1.bin; uživatelem uvedená cesta tests/core/fixtures/modes1.bin neexistuje. Soubor jsem nepřejmenoval ani nekopíroval.
- Velikost: 713 736 bytes = 356 868 komplexních vzorků.
- SHA-256: 3A33E16025DA8669149C780075950B4E908CA036EA21F9583C113F60D5FB3094.
- Existující BSD-3-Clause notice zůstává u fixture.

Oba vstupní soubory byly pouze čteny. Capture nebyl přepsán, ořezán ani přesunut.

## I/Q, DC, amplituda a clipping

Unsigned bajty jsou normalizované stejně jako v core: x = (u8 − 128) / 128. Tabulka uvádí škálované standardní odchylky jednotlivých kanálů.

| Metrika | Live capture | Fixture |
|---|---:|---:|
| I min / max byte | 0 / 255 | 0 / 255 |
| I mean byte | 126.52486 | 127.39175 |
| I centered mean | −0.0115246 | −0.0047520 |
| I standard deviation | 0.2488896 | 0.1374884 |
| Q min / max byte | 0 / 255 | 0 / 255 |
| Q mean byte | 126.54005 | 127.38493 |
| Q centered mean | −0.0114058 | −0.0048052 |
| Q standard deviation | 0.2489371 | 0.1374132 |
| I/Q std ratio | 0.999809 | 1.000547 |
| I/Q correlation | −0.000119 | −0.000345 |
| Complex mean power | 0.1241786 | 0.0378311 |
| RMS magnitude | 0.3523899 | 0.1945022 |
| Magnitude q10 | 0.089076 | 0.011049 |
| Magnitude q50 | 0.288323 | 0.024705 |
| Magnitude q90 | 0.542055 | 0.332008 |
| Magnitude q99 | 0.776313 | 0.727276 |
| Magnitude q99.9 | 0.965658 | 1.081234 |
| Pair has an I or Q byte at 0/255 | 0.032893 % | 0.157201 % |
| Pair has an I or Q byte <=1 or >=254 | 0.036425 % | 0.164767 % |

Magnitude quantiles use a fixed histogram over normalized power 0..2; their values are approximate. The live capture has a substantial negative DC mean of about 1.47 byte counts in both channels, but the I/Q means and standard deviations are closely matched and correlation is near zero. This does not show a significant I/Q channel imbalance.

Only 0.0329% of live sample pairs touch a byte rail; the near-rail percentage is 0.0364%. These counts do not indicate gross ADC clipping or hard overload. They are lower than the fixture percentages. A few rail hits alone are not proof of clipping.

The live q10 magnitude and median spectral bin power are higher than in the fixture. The q10 magnitude is only an uncalibrated lower-tail/background proxy, not a calibrated RF noise floor. The bytes contain no tuner gain calibration, antenna factor, reference input power or known transmitter level, so dBm and absolute SNR cannot be derived.

## Frequency-domain measurement

An in-memory PowerShell 7.6.9 / .NET analyzer streamed each file using a 64 KiB input buffer. It used a 16 384-sample complex Hann-window FFT, no overlap, 122.0703 Hz bins, and averaged all complete windows. The live file contributed 608 windows, covering 9 961 472 of 9 965 568 samples; the final 4 096 samples were not included in the FFT. The fixture contributed 21 windows.

The per-bin levels below are normalized relative to complex full scale; they are not calibrated RF power.

| Spectrum metric | Live capture | Fixture |
|---|---:|---:|
| Integrated mean power over FFT windows | 0.124174 | 0.038708 |
| Median bin power | 7.9630e−6 | 1.0492e−6 |
| DC bin power | 1.9436e−4 | 3.2017e−5 |
| Highest non-DC bin | +122.070 Hz, 5.9397e−5, −45.27 dBFS/bin | −65 795.898 Hz, 3.1543e−4, −38.02 dBFS/bin |
| Peak / median bin ratio | 8.73 dB | 24.78 dB |

The live top bins are approximately +122.1 Hz and −122.1 Hz, both about 8.7 dB above the median. Other displayed peaks are near the spectral median. The measurement does not show a strong narrowband interferer dominating the 2 MHz baseband. It also does not show the same elevated spectral structure as the fixture. The fixture is a separate short recording at unknown matched RF conditions, so this is not a calibrated receiver-to-receiver SNR comparison.

The live mean power is about 3.28 times the fixture mean power, while its q10 magnitude is about 8.1 times larger. This is consistent with higher broadband background or different gain scaling in the live capture, but it does not distinguish noise, AGC scaling or hardware gain.

## Candidate frames, timing and CRC

The project executable replayed the full live file and returned:

    mode=replay_u8iq accepted_iq_blocks=305 processed_iq_samples=9965568
    preamble_candidates=145591 candidate_frames=79635
    crc_valid_df17_frames=0 decoded_messages=0 tracked_aircraft=0

The same project executable returned for the fixture:

    mode=replay_u8iq accepted_iq_blocks=11 processed_iq_samples=356868
    preamble_candidates=728 candidate_frames=207
    crc_valid_df17_frames=142 decoded_messages=142 tracked_aircraft=1

A bounded-memory instrumentation pass mirrored the current detector’s 4 pulse slots, 12 gap slots, 0.01 pulse floor, 3.0 pulse/gap condition, 112 PPM bit pairs and 24-bit Mode S polynomial 0xFFF409. It matched the OpenADSB replay counts exactly for both files. Its detector state was a 240-sample power ring plus fixed histograms; it did not retain the capture. The detailed analyzer source was passed inline with Add-Type and was not saved as project code.

Live candidate properties:

- Preamble ratio: min 3.00, median approximately 3.43, p90 approximately 4.52, p99 approximately 6.38, max 17.31. Ratios are binned logarithmically and quantiles are approximate.
- Mean pulse power over candidate preambles: 0.28424; mean gap power: 0.07883.
- Preamble candidate spacing: min 1 sample, median 40 samples (20 µs), p90 165 samples (82.5 µs), max 3 473 samples, mean 65.83 samples. The 240-sample Mode S frame is 120 µs at 2 MS/s. Candidate positions are therefore densely overlapping and cannot be interpreted as actual message cadence.
- Preamble parity: 72 493 even, 73 098 odd. Candidate-frame parity: 39 560 even, 40 075 odd. There is no dominant integer-sample parity. This cannot measure sub-sample phase.
- Per-second preamble counts: 23 383, 30 702, 30 592, 30 382, 30 532. Candidate-frame counts: 10 934, 17 403, 17 327, 17 088, 16 883. The first second begins with roughly 0.19 s before the first candidate; later candidate rates stay near 30k preambles/s and 17k candidate windows/s.
- Candidate data bits: 4 455 840 ones and 4 463 280 zeros; one fraction 0.499583.
- DF values: all 32 five-bit codes occur 2 397 to 2 615 times. DF17 occurs 2 441 times, 3.065% of candidate windows, close to the 3.125% uniform-bit expectation. The descriptive Pearson chi-square is 35.49 for 31 degrees of freedom. Windows overlap, so this is not a formal independent-sample test.
- CRC syndrome popcount histogram for all candidate windows, k=0..24: 0, 0, 1, 9, 60, 197, 618, 1 632, 3 562, 6 273, 9 380, 11 810, 12 959, 11 920, 9 185, 6 087, 3 436, 1 616, 627, 200, 54, 8, 1, 0, 0. No syndrome is zero. Its center and shape are close to the binomial distribution expected from random 24-bit remainders; zero syndromes would be expected only about 0.0047 times under an independent random-bit model. That expectation is descriptive because candidate windows overlap.
- Candidate positions begin at samples 380 833, 381 585, 384 454, 384 534, 385 192, 388 665, 389 854, 390 610, 391 689 and 392 592. The first such candidate is about 0.1904 s into the stream.

Five highest pulse/gap-ratio DF17 candidate windows are shown below. Every one has a nonzero syndrome; their bit strings are not valid DF17 messages.

| Sample | Time (s) | Ratio | Pulse power | Gap power | One bits | Syndrome |
|---:|---:|---:|---:|---:|---:|---|
| 3 462 571 | 1.731286 | 8.6712 | 0.29056 | 0.033508 | 46 | DD85CB |
| 3 202 248 | 1.601124 | 8.1260 | 0.35751 | 0.043996 | 57 | F765C6 |
| 2 055 996 | 1.027998 | 7.8650 | 0.28159 | 0.035802 | 56 | F817B0 |
| 9 284 790 | 4.642395 | 7.7923 | 0.38564 | 0.049489 | 51 | 7B3A62 |
| 6 706 391 | 3.353196 | 7.5008 | 0.43179 | 0.057566 | 50 | CE6B3A |

Fixture comparison:

- Its median candidate preamble ratio is about 4.22 and p90 is 37.58, versus live 3.43 and 4.52.
- It has 152 DF17 candidate windows; 142 have syndrome zero and pass CRC. Live has 2 441 DF17 candidate windows and none pass CRC.
- Fixture candidate bit one fraction is about 0.4303; the large live candidate set is 0.4996.
- Fixture candidate positions are less dense: median spacing 162 samples (81 µs), p90 240 samples (120 µs), versus live median 40 samples (20 µs).

The nearly balanced live bits, nearly uniform DF values, random-like syndrome popcounts and dense short spacings show that these windows do not resemble valid Mode S transmissions. They are mostly noise-triggered detector candidates. Candidate counters are not valid-frame counts.

## Investigation of implementation assumptions

- I/Q byte order: the detector computes I² + Q² and then compares power. Swapping I and Q leaves every power sample unchanged, so byte-pair order by itself cannot explain these zero CRC results. I/Q means, standard deviations and correlation are also well balanced.
- U8 conversion: the same conversion processes the fixture to 142 valid DF17 messages. No conversion code or byte was modified.
- Sample rate: the demodulator assumes exactly 2 MS/s. capture-info records the requested 2 MS/s, but this raw format has no timestamps or clock metadata to independently prove the actual server rate.
- Preamble and PPM timing: the detector checks integer sample positions at 2 samples/µs, with no fractional sample phase recovery. The near-even parity split is consistent with no stable integer phase among the candidates but cannot prove timing alignment. A severe rate or timing mismatch cannot be fully ruled out from bytes alone.
- CRC: the existing 24-bit CRC implementation is unchanged. The fixture still returns 142 valid DF17 frames; no CRC was weakened.

## Root-cause assessment

The strongest evidence points to the specific capture containing broadband/noise-like IQ without usable ADS-B pulse structure. The candidate pattern is not a plausible stream of Mode S frames: among 79 635 candidate windows, DF values and syndrome popcounts look random, and all 2 441 DF17 candidates fail CRC. The lack of hard clipping and absence of a dominating spectral line argue against gross ADC overload or a strong narrowband interferer in this capture.

This does **not** identify which RF-side cause produced the noise-like file. Insufficient antenna signal, poor antenna/cable/placement, a noisy local RF environment, receiver gain/AGC behavior, tuning/clock issue, or an interval with no sufficiently strong traffic remain possible. A sample-rate or timing defect also cannot be conclusively excluded without an independently verified signal in the same capture. The earlier user-reported rtl_adsb success is not reproduced by this forensic run.

**Software fix: not justified.** Do not lower detector thresholds or change CRC. The present evidence favors an RF/source issue, but a controlled repeat with an independent indication of live ADS-B reception is needed to distinguish the remaining causes.

## Commands and test results

PowerShell 7.6.9. The analysis used an in-memory Add-Type C# pass; it opened both files read-only, used a 64 KiB file buffer, a 240-sample detector ring and a fixed-size 16 384-sample FFT working set. No Python, external package, installer or SDK was used. The C# analyzer was not saved as product code.

Project replay of the exact live capture:

    & '.\build-windows-etapa-1-9\core\Release\openadsb_rtl_tcp_probe.exe' --replay-u8iq '.\captures\live-rtl-sdr-20261230-01\samples.u8iq'

PASS — 305 accepted blocks, 9 965 568 samples, 145 591 preamble candidates, 79 635 candidate frames, 0 CRC-valid DF17.

Project replay of the existing fixture:

    & '.\build-windows-etapa-1-9\core\Release\openadsb_rtl_tcp_probe.exe' --replay-u8iq '.\tests\core\fixtures\dump1090-modes1.bin'

PASS — 11 accepted blocks, 356 868 samples, 728 preamble candidates, 207 candidate frames, 142 CRC-valid DF17 and 1 tracked aircraft.

Release build:

    & 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' --build build-windows-etapa-1-9 --config Release --target ALL_BUILD

PASS — exit code 0; MSBuild completed all five existing C++ targets.

CTest:

    & 'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe' --test-dir build-windows-etapa-1-9 -C Release --output-on-failure --verbose

PASS — 3/3 tests: openadsb_core_tests, openadsb_rtl_tcp_tests and openadsb_rtl_tcp_probe_fixture.

Integrity command:

    Get-FileHash -LiteralPath 'captures/live-rtl-sdr-20261230-01/samples.u8iq','tests/core/fixtures/dump1090-modes1.bin' -Algorithm SHA256

The hashes are listed above. git diff --check returned exit code 0; Git printed only existing LF/CRLF conversion warnings.

## Licensing and changed files

No dependency or license change was made. The project MIT LICENSE and the fixture BSD-3-Clause notice remain unchanged. The original capture remains untouched.

This stage created only the three requested report documents. No production C++, tests, CMake files, fixtures or capture bytes were changed. Nothing was committed or pushed.


