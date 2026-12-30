# OpenADSB Feeder – Etapa 1.10 completion matrix

| Requirement | Status | Evidence / limitation |
|---|---|---|
| Inspect complete live IQ capture with bounded memory | TESTED | Read-only streaming pass; 64 KiB input block, 240-sample power ring, fixed histograms and 16 384-sample FFT arrays; entire file processed without loading it as a whole |
| Preserve original capture | TESTED | File was read only; size 19 931 136 bytes and SHA-256 recorded |
| I/Q distributions and DC/imbalance | IMPLEMENTED | Mean, standard deviation, min/max, channel correlation and rail rates measured for both live and fixture |
| Magnitude/power distribution and clipping | IMPLEMENTED | Mean power, RMS magnitude, quantiles, rail and near-rail percentages measured |
| Frequency-domain spectrum | IMPLEMENTED | Hann FFT, 16 384 samples, 122.0703 Hz bins; live 608 windows, fixture 21 |
| Candidate positions and spacing | IMPLEMENTED | First positions, even/odd counts, per-second counts and spacing summary measured |
| Pulse/gap ratio and PPM bit statistics | IMPLEMENTED | Ratios, pulse/gap powers, bit balance and margin summaries measured |
| DF distribution and CRC syndromes | IMPLEMENTED | 79 635 live candidate windows; 2 441 DF17; zero zero-syndrome frames; syndrome popcount histogram recorded |
| Representative candidate frames | IMPLEMENTED | Five strongest-ratio DF17 candidate windows reported with position, ratio and nonzero syndrome |
| I/Q ordering analysis | IMPLEMENTED | Magnitude-only core is invariant to swapping I and Q; measured channel balance is close |
| Same-file OpenADSB live capture replay | TESTED | 305 blocks, 9 965 568 samples, 145 591 preambles, 79 635 candidates, zero valid DF17 |
| Existing fixture replay through OpenADSB | TESTED | 11 blocks, 356 868 samples, 142 valid DF17 and one tracked aircraft |
| Windows Release ALL_BUILD | BUILD VERIFIED | Command completed with exit code 0; five C++ targets reported built |
| CTest suite | TESTED | 3/3 tests passed |
| Current source rebuild relative to prior Etapa 1.9 | BUILD VERIFIED | Release ALL_BUILD reran successfully; no production sources changed in Etapa 1.10 |
| Independent RTL-SDR hardware verification | HARDWARE VERIFIED = NOT RUN | This stage analyzed the provided capture; the receiver was not reconnected |
| Capture provenance independently confirmed | NOT RUN | Hardware/source provenance is user-provided; this run inspected bytes and metadata only |
| Gross ADC saturation in supplied capture | TESTED | 0.032893% pairs touched byte rail; no gross clipping evidence |
| Strong narrowband interference dominates baseband | TESTED | Highest non-DC bin is 8.73 dB over median; no dominating line found |
| Specific RF cause | BLOCKED | No antenna/reference-level/independent receiver measurement; capture is noise-like but RF cause remains undetermined |
| Confirmed software defect in demodulator | BLOCKED | No defect demonstrated; timing/sample-rate edge cases cannot be excluded from this file alone |
| DSP threshold or CRC change | NOT RUN | No change justified; fixture result remains intact |
| MIT/BSD license changes or new dependencies | NOT RUN | None made |
| Commit or push | NOT RUN | None made |

## Conclusion

The supplied live capture does not contain a measurable population of CRC-valid DF17 frames. Its candidate frame bit, DF and syndrome distributions are noise-like, while the existing fixture retains 142 valid messages. The evidence favors a problem with usable signal in the capture rather than a demonstrated CRC or I/Q byte-order bug. A specific RF root cause and a possible severe sample timing/rate mismatch still require independent RF evidence.


