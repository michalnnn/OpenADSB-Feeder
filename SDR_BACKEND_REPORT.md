# SDR backend report

## Current implementation

`sdr/include/openadsb/sdr/ISdrDevice.hpp` defines a platform-neutral device/backend contract for enumeration, device information, open/close, tune/configure, AGC, start/stop, bounded sample reads, monotonic timestamps, overrun state and explicit errors. It documents the need to serialize control operations and unblock reads on stop/close.

A test-only fake implements this interface in `tests/core/station_location_tests.cpp` and has source assertions for enumeration, unknown IDs, lifecycle state, bounded sample reads and timestamp/overrun metadata. It is not compiled or run here and is not a product backend.

## Backend and license decision

No production RTL-SDR, SDRplay, Airspy, HackRF, SoapySDR, LimeSDR or USRP backend was added. No SDR SDK or library dependency/license was accepted. `LICENSES.md`, `SDR_SUPPORT.md` and `SDR_COMPATIBILITY_MATRIX.md` hold the candidate-level review. RTL-SDR Blog V4/R828D support, NDK compilation, Android USB FD adoption and distribution obligations still require a separately reviewed backend choice and hardware validation.

The MIT project license is unchanged. The only included third-party binary data is the approved `modes1.bin` test fixture, with its BSD-3-Clause notice and full license text preserved separately.

## Verification state

- Contract source: **IMPLEMENTED**.
- Fake contract test source: **IMPLEMENTED**; CTest **NOT RUN** because CMake/CTest/compiler are absent.
- Concrete backend: **BLOCKED** pending license/distribution review, implementation and physical RTL-SDR V4/R828D tests.
- Hardware reception: **NOT RUN**.

