# Etapa 2.0 – Hardware verification

## Scope and status

This work did not attach to or control a physical SDR. Status: **NOT RUN**. The C++ rtl_tcp adapter was verified against a local fake TCP server, not an RTL-SDR device. The device API and protocol tests cannot establish RF reception.

## Observed local state

- Checked for `rtl_tcp`, `rtl_adsb` and `rtl_test` processes: none were returned.
- Checked for a TCP listener on port 1234: none was returned.
- No physical RTL-SDR session was available to this pass.
- Previously supplied user evidence reports that official RTL-SDR Blog tools recognized an RTL-SDR Blog V4L Lite and received Mode S traffic. That evidence is historical and does not verify this adapter or these code changes.

## Software evidence, kept separate from hardware

- Fake loopback rtl_tcp server: received the 12-byte RTL0 header, validated 1090 MHz/2 MS/s and AGC commands, emitted fragmented unsigned 8-bit IQ, and accepted reconnect after a simulated disconnect.
- Adapter-to-core synthetic DF17 test: loopback bytes reached `ReceiverPipeline` and produced one accepted test frame.
- Public IQ fixture `tests/core/fixtures/dump1090-modes1.bin`: 356,868 samples; 728 preamble candidates; 207 candidate frames; 142 CRC-valid DF17; 142 decoded messages; one tracked aircraft.
- Real capture `captures/live-rtl-sdr-20261230-01/samples.u8iq`: 9,965,568 samples; 145,591 candidates; 79,635 candidate frames; zero CRC-valid DF17; zero decoded messages; zero tracked aircraft. Replay exit 0 means file processing completed, not that aircraft were decoded.

## Hardware verification still required

1. Start a separately installed rtl_tcp server bound to loopback and confirm the server/device model, frequency, sample rate and gain using the user's approved RTL-SDR distribution.
2. Start the project's adapter in a worker thread; record its server header, requested commands, sample counts, timeouts and disconnect status.
3. Save a bounded raw IQ capture without replacing existing captures; record SHA-256 and exact capture settings.
4. Replay that exact capture with the project probe and compare selected frames to an independent decoder from a separately approved local tool.
5. Repeat with device unplug/replug, server restart, repeated START/STOP and a sustained capture.
6. Record results as HARDWARE VERIFIED only for actions actually completed on the physical V4L Lite.

No capture was deleted or overwritten. No direct USB backend is claimed.