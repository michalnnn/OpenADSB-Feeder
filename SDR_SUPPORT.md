# SDR support status

No SDR device is currently supported by this application. The repository contains a platform-neutral C++ contract in `sdr/include/openadsb/sdr/ISdrDevice.hpp`, but no USB code, driver dependency or concrete backend. No device has been hardware tested.

| Device family | Windows | Linux | macOS | Android | Current status |
|---|---|---|---|---|---|
| RTL-SDR Blog V3/V4 | Not implemented | Not implemented | Not implemented | Not implemented | Candidate only; licensing/backend decision remains open |
| SDRplay | Not implemented | Not implemented | Not implemented | Not implemented | Proprietary SDK not included; permission and redistribution review required |
| Airspy | Not implemented | Not implemented | Not implemented | Not implemented | Candidate only; no SDK or backend selected |
| HackRF | Not implemented | Not implemented | Not implemented | Not implemented | Candidate only; no backend selected |
| SoapySDR | Not implemented | Not implemented | Not implemented | Not implemented | Abstraction candidate; module/dependency licenses need review |
| LimeSDR | Not implemented | Not implemented | Not implemented | Not implemented | Candidate only; no backend selected |
| USRP | Not implemented | Not implemented | Not implemented | Not implemented | Candidate only; no backend selected |

The interface separates device enumeration (`ISdrBackend`) from a device session (`ISdrDevice`). Device info, center frequency, sample rate, optional gain, AGC, sample blocks, monotonic timestamp, overrun flag, lifecycle state and explicit errors are represented without platform handles. A test-only fake implements this contract inside `tests/core/station_location_tests.cpp`; it checks caller-visible lifecycle and metadata but is not a product backend. Implementations must still define their control/read thread rules and unblock pending reads on stop/close.

Android USB permission, `UsbDeviceConnection` ownership, descriptor passing and detach/reconnect behavior remain unimplemented. No SDR library was added and no license decision was made. See `LICENSES.md` and `USB_DESIGN.md` before selecting one.
