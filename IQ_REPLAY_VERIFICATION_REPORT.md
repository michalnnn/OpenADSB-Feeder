# IQ replay verification report — Etapa 1.4

## Fixture identity

The project test source reads `tests/core/fixtures/dump1090-modes1.bin`, the public `testfiles/modes1.bin` capture from antirez/dump1090. The file is 713,736 bytes, unsigned interleaved 8-bit I/Q at 2 MS/s, with SHA-256 `3A33E16025DA8669149C780075950B4E908CA036EA21F9583C113F60D5FB3094`. Its BSD-3-Clause notice and complete license text are present beside it. Etapa 1.4 independently rechecked the file length and SHA-256 with PowerShell.

The source test reads the fixture in 64 KiB byte chunks and passes each block to the project's `ReceiverPipeline::processUnsigned8BitIqBlock`; it does not call an external decoder. The source would make 11 chunks for this file, but that is a calculated input partition, not a measured accepted-block count.

## Source audit

The pipeline validates even I/Q byte count and sample-index range, converts unsigned bytes, checks finite complex samples, buffers contiguous incomplete tails, resets on a sample-index discontinuity, extracts fixed 240-sample DF17 candidates and only forwards CRC-valid messages. It reports preamble candidates, sliced frame candidates and CRC-valid DF17 messages separately. The test source additionally counts accepted blocks, samples, unique ICAO addresses and tracker entries.

One static buffer-lifecycle issue was corrected in `core/src/iq_demodulator.cpp`: after scanning, it now discards consumed samples and retains only a tail that could not yet form a complete frame. A regression assertion feeds a third contiguous frame after a two-frame block and checks that it is emitted once and that the CRC counter reaches three. The new assertion has not been run.

## Actual replay result

**BLOCKED / NOT RUN.** The Windows host has no CMake, CTest or C++ compiler. No OpenADSB executable was built, and `modes1.bin` was not replayed. The following runtime results are therefore **unknown**, not zero:

| Counter | Actual result |
|---|---|
| Accepted IQ blocks | Unknown — NOT RUN |
| Processed IQ samples | Unknown — NOT RUN |
| Detected preambles | Unknown — NOT RUN |
| Sliced frame candidates | Unknown — NOT RUN |
| CRC-valid DF17 frames | Unknown — NOT RUN |
| Decoded messages | Unknown — NOT RUN |
| Unique decoded ICAO addresses | Unknown — NOT RUN |
| Tracked aircraft | Unknown — NOT RUN |

To obtain the required results after installing the Windows C++ toolchain, run `scripts/windows/configure-core.ps1`, `scripts/windows/build-core.ps1`, and `scripts/windows/test-core.ps1`. The CTest output must include the `modes1.bin:` line; record its actual values from that run.

The fixture replay source is **IMPLEMENTED**, its identity is **TESTED**, and its decoder/runtime behavior is **NOT RUN**. No helper-script output is used as a substitute.
