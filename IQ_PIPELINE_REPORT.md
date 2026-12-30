# IQ pipeline report

## Implemented source path

`ReceiverPipeline::processUnsigned8BitIqBlock` validates interleaved byte pairs and sample-index ranges, converts unsigned 8-bit I/Q to normalized complex samples and forwards blocks to the project `IqDemodulator`. The demodulator assumes exactly 2 MS/s and correctly timed samples, checks the four-pulse preamble, slices 112 PPM bits, accepts only CRC-valid DF17 through the project decoder, and hands decoded messages to the common aircraft tracker. It retains partial samples across contiguous blocks and drops the pending tail after a sample-index gap or invalid input.

Cumulative counters now distinguish preamble candidates, fully sliced frame candidates and CRC-valid DF17 frames. The fixture test also counts accepted blocks, processed samples, decoded messages, unique decoded ICAO addresses and current tracked aircraft.

## Source test coverage

Synthetic source assertions cover unsigned IQ mapping, every split point through a 240-sample DF17 frame, two consecutive frames in one block, timestamp/sample index, discontinuity, uniform low-level background, malformed byte pairs, NaN, overflowing sample ranges, invalid CRC and tracker forwarding. A test-only SDR contract double does not produce IQ for the pipeline and does not claim hardware support.

The real-data test uses the project `ReceiverPipeline` on `tests/core/fixtures/dump1090-modes1.bin` in 64 KiB chunks. It does not use a helper decoder. The fixture is 713,736 bytes and PowerShell verified SHA-256 `3A33E16025DA8669149C780075950B4E908CA036EA21F9583C113F60D5FB3094`. Its upstream BSD-3-Clause text and notice are preserved beside it.

## Actual measured results

**NOT RUN.** The C++ test target was not compiled or executed because CMake, CTest and a C++ compiler are unavailable. Therefore the following values are intentionally unknown: IQ blocks, processed samples, preambles, frame candidates, CRC-valid DF17 frames, decoded messages, unique ICAO addresses and tracked aircraft. The earlier helper-script analysis is not an OpenADSB project test and is not included as a result.

## Limits

No timing/carrier recovery, gain control, resampling, short Mode S replies, SDR hardware or production sensitivity is verified. No C++ test assertion has been executed in this environment.

