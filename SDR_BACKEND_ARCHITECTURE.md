# SDR backend architecture

## Current implementation

`sdr/include/openadsb/sdr/ISdrDevice.hpp` defines the platform-neutral contract:

- `ISdrBackend::enumerateDevices()` and `createDevice(id)`;
- `ISdrDevice` open/configure/frequency/rate/gain/AGC/start/read/stop/close lifecycle;
- `SampleBlock` with complex float samples, monotonic timestamp and overrun flag;
- `Closed`, `Open`, `Streaming`, and `Error` statuses and explicit error codes.

This is an API contract only. There is no RTL-SDR, Airspy, SDRplay, SoapySDR, USB, TCP or other production adapter. The test fake is confined to core tests. The core accepts interleaved unsigned 8-bit I/Q conversion and demodulates at 2 MS/s.

## Recommended separation

Keep acquisition behind the existing device abstraction and feed the same receiver core regardless of hardware:

```text
RTL-SDR / other SDR
        |
platform adapter or separately installed helper
        |
bounded sample queue (U8 IQ or complex float, one documented conversion)
        |
single receiver worker -> ReceiverPipeline -> immutable snapshots/events
        |
Qt / Android / future web service
```

The first licensing candidate is a separately installed/user-managed `rtl_tcp` process and an independently written client. The process boundary avoids linking `librtlsdr` into the MIT application and avoids bundling a vendor executable. This option is not implemented, does not by itself settle all legal questions, and needs owner/legal review in [SDR_LICENSE_AUDIT.md](SDR_LICENSE_AUDIT.md). Do not copy upstream implementation code into the client.

`rtl_tcp` provides unsigned 8-bit interleaved I/Q at its source-defined TCP interface. A client must parse a fragmented connection greeting, configure frequency/rate/gain/AGC, and pass contiguous sample ranges into one receiver worker. The protocol is unauthenticated and unencrypted; bind only to loopback or a trusted private interface. The upstream implementation is a protocol reference, not a dependency to link.

## Device identity and configuration

- Enumerate accessible endpoints, then let the user select a stable device ID. Prefer serial plus backend identity where available; VID/PID alone identifies a family and can be shared.
- Report manufacturer/model/serial and capabilities separately from the mutable selected device ID.
- Default ADS-B tuning is center frequency 1,090,000,000 Hz and sample rate 2,000,000 samples/s, matching the current demodulator. Reject or explicitly resample unsupported rates; do not silently claim compatibility.
- Gain and AGC are backend capabilities, not universal controls. Expose automatic gain only when supported and return a clear `UnsupportedConfiguration` error otherwise.
- Re-query and reselect after detach. Do not assume a reopened device has the same USB handle or permission grant.

## Ownership, lifecycle, and threading

Use a single acquisition worker as owner of the device handle and non-thread-safe `ReceiverPipeline`. UI/service code sends commands to that worker and receives copied immutable status/aircraft snapshots through queued events. Never call blocking `readSamples()` from the Qt GUI thread or Android main thread.

1. `Closed -> open -> Open`; fail without starting a worker if permission, device or transport is unavailable.
2. Apply complete frequency/rate/gain/AGC config while `Open`; return an unsupported setting by name.
3. Start the worker and device, then `Open -> Streaming`; publish an explicit connecting/streaming state.
4. Read bounded chunks into a bounded queue. Track sample sequence, monotonic time, queue drops and backend overrun.
5. On stop, error, disconnect or shutdown, request cancellation first. Ensure a pending read is released, stop the device, join the worker, then close/release the handle. Never free a handle while a reader may use it.
6. On a stream gap/overrun, call `ReceiverPipeline::resetStream()` before the next block so no Mode S frame is assembled across missing IQ.
7. Reconnect as a new open/configure/start cycle. Use backoff and an explicit state; do not reuse stale descriptor/USB permission.

The current interface comment requires stop/close to release a pending read, but the type has no cancellation token/timeout, capabilities model or enumeration error result. Before a live adapter is built, define whether `readSamples` is bounded or cancellable, serialize control calls, expose queue/overrun counters and specify `stop()` racing a read. Fake tests should block a read and prove cancellation/join ordering before hardware testing.

### IQ and timestamps

`SampleBlock` currently stores `std::complex<float>`. If an adapter receives U8 I/Q, convert exactly once using the core's `convertUnsigned8BitIq` contract or evolve the adapter boundary to carry bytes. Preserve sample sequence across short reads and use a monotonic capture origin. The current pipeline derives message wall-clock time from epoch plus sample index at 2 MS/s; a future adapter must state how it maps its monotonic clock to capture epoch. Do not infer sample continuity from callback arrival time.

Queue capacity must be bounded. On overflow, discard whole sample blocks only with a recorded sequence gap/overrun, increment a visible loss counter, and reset demodulator continuity. Do not block a UI thread to apply backpressure.

## RTL-SDR options

### External `rtl_tcp` helper (candidate, not implemented)

The user launches the separately installed RTL-SDR Blog tool. OpenADSB connects to a configured local TCP endpoint and feeds U8 IQ into the common core. Test the client against an in-process fake server for fragmented greeting/header, short reads, command serialization, disconnect, cancellation, reconnect and exact U8 byte order. The exact helper binary/tool license and distribution boundary need review. Do not bundle the EXE or DLL as part of this proposal.

### Native linked driver (blocked)

Osmocom and RTL-SDR Blog `librtlsdr` can operate Blog V4/V4L hardware, but their projects declare GPL-2.0. Direct linking or copying driver source into the MIT application is not authorized by the current project decision. This remains blocked until the project owner makes an explicit license/distribution decision.

### Other radios

Keep other backends as independent adapters. Evaluate the exact module, native library, firmware, SDK and redistribution terms for each selected release. A permissively licensed Soapy wrapper does not change the license of its transitive driver. Airspy can be considered separately against the exact libairspy release. SDRplay's vendor API is an external, not-yet-approved SDK prerequisite. None is implemented here.

## Android USB descriptor ownership

No Android USB path exists today. If a future backend passes `UsbDeviceConnection.fileDescriptor` through JNI, Android must first enumerate the device and grant `UsbManager` permission. Kotlin retains the `UsbDeviceConnection` for the whole native session; native opens/uses the descriptor only after permission and must stop its worker/close native handles before Kotlin closes the connection. Detach must signal cancellation, wait for the worker, then close the connection. Reattach requires a new permission request and fresh connection/descriptor.

If the chosen native stack uses `libusb_wrap_sys_device`, audit the exact libusb version's ownership/close semantics and do not let both layers close the same underlying descriptor. The current `rtl-sdr-rs` `open_with_fd` documentation is not adopted; its source provenance, V4L support and descriptor semantics need separate review. Current JNI exports only smoke-test and station-validation calls, so it must not be described as USB capable.

## Test plan before hardware release

- Fake backend: state transitions, invalid configs, repeat start/stop, close during read, blocked read cancellation and error/reopen behavior.
- Transport fake server: fragmented greeting, short reads, EOF, malformed header, connect timeout, stop cancellation, reconnect and option changes.
- IQ boundary: U8 ordering/scaling, odd byte count, empty/partial chunks, exact sequence/timestamp, overrun and queue drop reset.
- Core regressions: independently sourced DF17/CRC/callsign/CPR vectors and `dump1090-modes1.bin` replay; retain its BSD-3-Clause notice.
- Device: test V4 and V4L by stable model/serial, 1090 MHz/2 MS/s, gain/AGC, detach while streaming, repeated start/stop and a saved raw IQ capture. Compare project-decoded frames to independent expectations.
- UI: verify start/stop and device-loss events stay responsive; do not publish fake aircraft as live data.

Current project CTest passes the core test/replay suite. It does not cover USB hardware, a real transport client, blocked-read cancellation, or the user's V4L Lite capture.

