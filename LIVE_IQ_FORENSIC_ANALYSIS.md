# Live IQ forensic analysis

## Scope and method

This document compares the supplied live RTL-SDR raw capture with the existing known-good fixture. The analysis is read-only. Neither binary was modified.

The actual fixture path in this checkout is tests/core/fixtures/dump1090-modes1.bin (713 736 bytes). The requested tests/core/fixtures/modes1.bin path is absent, so no file was renamed or synthesized. The fixture SHA-256 matches the existing fixture notice: 3A33E16025DA8669149C780075950B4E908CA036EA21F9583C113F60D5FB3094.

The live capture is captures/live-rtl-sdr-20261230-01/samples.u8iq, 19 931 136 bytes, SHA-256 ACFDC854B4217E9DDBD740C570E2848B29D586A2CCF0FA39A0D2D7FE1D022F60. capture-info.txt says interleaved unsigned U8 I/Q, 2 MS/s, 1090 MHz, 9 965 568 complex samples, and a 32 MiB cap not reached.

A PowerShell 7.6.9 in-memory C# analysis pass used sequential 64 KiB reads, a 240-sample power ring for candidate inspection, fixed histograms/top-candidate records, and a second pass with 16 384-sample non-overlapping Hann FFTs. It never retained the full capture. Its detector instrumentation reproduced the exact core preamble/candidate/CRC counts for both files. The analyzer source was inline and was not saved as project code.

## Signal statistics

Normalized channels use the same expression as the C++ core: (byte − 128) / 128.

| Metric | Live capture | Fixture |
|---|---:|---:|
| I byte minimum / maximum | 0 / 255 | 0 / 255 |
| I mean byte | 126.52486 | 127.39175 |
| I centered mean | −0.0115246 | −0.0047520 |
| I standard deviation | 0.2488896 | 0.1374884 |
| Q byte minimum / maximum | 0 / 255 | 0 / 255 |
| Q mean byte | 126.54005 | 127.38493 |
| Q centered mean | −0.0114058 | −0.0048052 |
| Q standard deviation | 0.2489371 | 0.1374132 |
| I/Q standard-deviation ratio | 0.999809 | 1.000547 |
| I/Q correlation | −0.000119 | −0.000345 |
| Mean complex power | 0.1241786 | 0.0378311 |
| RMS magnitude | 0.3523899 | 0.1945022 |
| Magnitude q10 | 0.089076 | 0.011049 |
| Magnitude q50 | 0.288323 | 0.024705 |
| Magnitude q90 | 0.542055 | 0.332008 |
| Magnitude q99 | 0.776313 | 0.727276 |
| Magnitude q99.9 | 0.965658 | 1.081234 |
| Pair has an I or Q byte at 0/255 | 0.032893% | 0.157201% |
| Pair has an I or Q byte <=1 or >=254 | 0.036425% | 0.164767% |

The q10 magnitude is only a lower-tail background proxy. It is not a calibrated noise-floor or SNR measurement. Receiver gain, antenna factor, RF input power and noise bandwidth calibration are absent.

Live I and Q have a similar mean and spread; their correlation is essentially zero. The live DC mean is about −1.47 raw byte counts in both channels. Rail hits are rare and less frequent than in the fixture, which does not support gross ADC saturation.

The live sample distribution has much more power in its low and median magnitude range than the fixture. The live median magnitude is 0.288 versus 0.0247 in the fixture; its q10 proxy is about 8.1 times larger. This is consistent with higher broadband background or different gain scaling, not proof of a particular RF fault.

## Baseband spectrum

The complex sample stream is centered on the requested 1090 MHz tune. With 2 MS/s, the observed baseband span is nominally −1 MHz to +1 MHz.

FFT settings: 16 384 complex samples, Hann window, no overlap, 122.0703 Hz resolution. The live file contributed 608 full windows (9 961 472 samples; 4 096 tail samples omitted from the FFT). The fixture contributed 21 full windows.

| Metric | Live capture | Fixture |
|---|---:|---:|
| Integrated mean power over FFT windows | 0.124174 | 0.038708 |
| Median bin power | 7.9630e−6 | 1.0492e−6 |
| DC bin power | 1.9436e−4 | 3.2017e−5 |
| Peak non-DC bin | +122.070 Hz, 5.9397e−5, −45.27 dBFS/bin | −65 795.898 Hz, 3.1543e−4, −38.02 dBFS/bin |
| Peak-to-median ratio | 8.73 dB | 24.78 dB |

Top live non-DC bins (frequency Hz, power, dB relative to complex full scale):

| Frequency | Power | dBFS/bin |
|---:|---:|---:|
| +122.070 | 5.9397e−5 | −45.273 |
| −122.070 | 5.7762e−5 | −45.394 |
| −2685.547 | 1.4843e−5 | −51.295 |
| −976.562 | 1.4621e−5 | −51.360 |
| −1342.773 | 1.4574e−5 | −51.375 |
| +732.422 | 1.4558e−5 | −51.379 |
| −1586.914 | 1.4505e−5 | −51.395 |
| −2563.477 | 1.4446e−5 | −51.412 |

The pair near ±122 Hz is the only clear non-DC elevation; it is 8.73 dB above median. There is no single non-DC tone dominating the recorded 2 MHz band. The strongest fixture bins are clustered near −65.8 kHz and are about 24.8 dB above the fixture median. Because gain and capture conditions are not matched, this is a structure comparison rather than calibrated signal-strength comparison.

## Candidate structure

OpenADSB’s existing replay executable reported:

| Metric | Live capture | Fixture |
|---|---:|---:|
| Accepted replay blocks | 305 | 11 |
| Complex samples | 9 965 568 | 356 868 |
| Preamble candidates | 145 591 | 728 |
| Candidate frames passing data-power gate | 79 635 | 207 |
| Candidate DF17 windows | 2 441 | 152 |
| CRC-valid DF17 | 0 | 142 |
| Decoded messages | 0 | 142 |
| Tracked aircraft | 0 | 1 |

The current detector’s preamble ratio must be at least 3.0. In live data, the measured candidate ratios are min 3.0, median 3.43, p90 4.52, p99 6.38, max 17.31. In the fixture they are min 3.0002, median 4.22, p90 37.58, p99 56.89, max 64.61. Live candidates cluster close to the acceptance threshold; genuine fixture preambles include much stronger pulse-to-gap contrast.

Preamble spacing in live data has minimum 1 sample, median 40 samples (20 µs), p90 165 samples (82.5 µs), max 3 473, mean 65.83. One 112-bit Mode S frame plus its preamble occupies 240 samples, or 120 µs. The live candidate spacing is therefore too dense to represent a clean sequence of independent messages and is dominated by overlapping detections. Fixture spacing is median 162 samples (81 µs), p90 240 samples (120 µs), mean 487.74, max 7 856.

Live preamble candidate counts by second are 23 383, 30 702, 30 592, 30 382 and 30 532. Candidate frame counts are 10 934, 17 403, 17 327, 17 088 and 16 883. The rate is nearly stationary after the first roughly 0.19 s. The first 20 preamble positions start at sample 380 833 and include 381 585, 384 454, 384 534, 385 192, 388 665, 389 854, 390 610, 391 689 and 392 592.

Sample-index parity is balanced: 72 493 even and 73 098 odd preamble candidates; 39 560 even and 40 075 odd candidate frames. That does not reveal a stable integer sample phase. The stream is sampled at 2 MS/s, so fractional pulse timing cannot be reconstructed from the stored sample grid alone.

## PPM decisions, DF and syndromes

Across the 79 635 live candidate frames, the data slicer made 4 455 840 one decisions and 4 463 280 zero decisions. One fraction is 0.499583. The candidate half-bit power-margin mean is 0.1320, median 0.1311 and p90 0.1487.

The five-bit DF distribution is:

| DF | Count | DF | Count | DF | Count | DF | Count |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 0 | 2397 | 8 | 2552 | 16 | 2429 | 24 | 2435 |
| 1 | 2423 | 9 | 2491 | 17 | 2441 | 25 | 2529 |
| 2 | 2558 | 10 | 2480 | 18 | 2462 | 26 | 2450 |
| 3 | 2461 | 11 | 2551 | 19 | 2534 | 27 | 2563 |
| 4 | 2447 | 12 | 2543 | 20 | 2555 | 28 | 2458 |
| 5 | 2540 | 13 | 2411 | 21 | 2438 | 29 | 2526 |
| 6 | 2468 | 14 | 2518 | 22 | 2471 | 30 | 2463 |
| 7 | 2465 | 15 | 2615 | 23 | 2467 | 31 | 2494 |

Counts range from 2 397 to 2 615. The uniform expectation is 2 488.6 per DF. A descriptive Pearson chi-square is 35.49 with 31 degrees of freedom. Candidate windows overlap, so the counts are not independent; the distribution is used as a noise-like structure check, not as a formal p-value.

CRC syndrome popcount histogram across live candidate windows, k=0..24:

    0, 0, 1, 9, 60, 197, 618, 1632, 3562, 6273, 9380, 11810, 12959,
    11920, 9185, 6087, 3436, 1616, 627, 200, 54, 8, 1, 0, 0

No live candidate has a zero syndrome. The observed middle of the histogram closely follows the binomial shape expected for random 24-bit remainders: k=11 has 11 810 observed versus 11 848 expected; k=12 has 12 959 versus 12 836; k=13 has 11 920 versus 11 848. Under an independent random-bit model, 79 635 windows would yield about 0.00475 zero syndromes. Overlapping windows invalidate a formal independent-trial calculation, but zero CRC-valid frames are entirely consistent with the measured noise-like candidates.

For the known-good fixture, 152 windows have DF17; 142 have syndrome zero and pass CRC. This is a material contrast with the live file’s 2 441 DF17 windows and zero CRC passes.

Five highest-ratio DF17 candidate windows in the live file:

| Sample | Seconds | Ratio | Pulse power | Gap power | One bits | Syndrome |
|---:|---:|---:|---:|---:|---:|---|
| 3 462 571 | 1.731286 | 8.6712 | 0.29056 | 0.033508 | 46 | DD85CB |
| 3 202 248 | 1.601124 | 8.1260 | 0.35751 | 0.043996 | 57 | F765C6 |
| 2 055 996 | 1.027998 | 7.8650 | 0.28159 | 0.035802 | 56 | F817B0 |
| 9 284 790 | 4.642395 | 7.7923 | 0.38564 | 0.049489 | 51 | 7B3A62 |
| 6 706 391 | 3.353196 | 7.5008 | 0.43179 | 0.057566 | 50 | CE6B3A |

Their 24-bit syndromes are all nonzero. Even the strongest DF17-like candidate windows do not form valid messages.

## Signal-path checks

1. U8 conversion: the existing formula and byte order are unchanged. The same executable converts and decodes the fixture to 142 valid DF17.
2. I/Q order: this core detects magnitude only. Swapping I and Q preserves I²+Q² exactly, so byte-pair I/Q order cannot change preamble or bit decisions in this demodulator.
3. Sample rate: the raw file has no sample timestamps. capture-info records the requested 2 MS/s; the user says the server confirmed it. The raw sample count is consistent with roughly 4.983 seconds at 2 MS/s, but this alone cannot independently validate the RTL sample clock.
4. Timing: the detector evaluates integer sample positions and has no fractional sample phase recovery. Balanced parity and random-like candidate bits do not demonstrate a particular timing bug. The possibility of a severe rate/timing mismatch remains open.
5. Preambles: live ratio values bunch near the 3.0 threshold, and candidates occur every 20 µs at the median. This is evidence for many false detections rather than a stream of valid preambles.
6. PPM: half-bit decisions are almost exactly balanced, and the candidate DF/syndrome distributions are noise-like.
7. CRC: the existing CRC is validated against 142 fixture frames. No CRC change or bypass is appropriate.

## Assessment and next RF evidence

For this exact capture, the evidence shows no usable Mode S frames and many noise-triggered candidate windows. It does not show gross ADC clipping or one strong narrowband interferer. The data are more consistent with broadband background / low signal contrast than with a clean live ADS-B signal.

The underlying physical cause is not resolved. A controlled repeat should verify, immediately before or after capture, that the same receiver and antenna decode current traffic with the official receiver tool; record exact rtl_tcp startup/configuration output and use a known active location/time. If live decode still fails, compare captures at explicitly documented manual gain settings and inspect antenna/cable/placement and local RF interference. Keep each capture separate and preserve its original hash. Do not tune software thresholds until a known transmitted Mode S waveform is visible in the capture.

## Commands

OpenADSB live capture replay:

    & '.\build-windows-etapa-1-9\core\Release\openadsb_rtl_tcp_probe.exe' --replay-u8iq '.\captures\live-rtl-sdr-20261230-01\samples.u8iq'

Output: 305 blocks, 9 965 568 samples, 145 591 preamble candidates, 79 635 candidate frames, 0 CRC-valid DF17, 0 messages, 0 aircraft.

OpenADSB fixture replay:

    & '.\build-windows-etapa-1-9\core\Release\openadsb_rtl_tcp_probe.exe' --replay-u8iq '.\tests\core\fixtures\dump1090-modes1.bin'

Output: 11 blocks, 356 868 samples, 728 preamble candidates, 207 candidate frames, 142 CRC-valid DF17, 142 messages, 1 aircraft.

Windows Release build and CTest commands and results are recorded in ETAPA_1_10_REPORT.md.

