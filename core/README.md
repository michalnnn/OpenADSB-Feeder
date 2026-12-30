# Shared C++ core

`openadsb_core` is a dependency-free C++17 library. It implements `StationLocation` validation and great-circle distance/bearing calculations, DF17 CRC/address/type extraction, identification callsigns, Q-bit barometric altitude, type-code 19 airborne velocity subtypes 1–4, surface movement/track fields, airborne and surface CPR resolution, and a bounded single-owner aircraft tracker. Surface CPR requires a nearby reference coordinate; the tracker can resolve buffered CPR pairs when that reference is configured. Known-frame, velocity-vector, surface-position and tracker behavior have deterministic C++ tests; these tests have not yet been built in the current environment.

`IqDemodulator` converts already-acquired complex samples at exactly 2 MS/s into candidate 112-bit DF17 frames using magnitude-based preamble detection and PPM slicing. `ReceiverPipeline` joins that demodulator to `AircraftTracker` and also accepts interleaved unsigned 8-bit IQ blocks. It retains partial tails across contiguous blocks, resets after sample-index discontinuities, returns only CRC-valid DF17 messages and exposes cumulative preamble/frame/CRC counters. It does not configure or receive from hardware, resample, correct frequency/timing, decode short replies, or support DF18.

The core does not implement persistence, USB access, networking or platform UI. Public headers are under `include/openadsb/`; hardware-independent CMake tests are under `tests/core/`.

See [the core API documentation](../docs/CORE_API.md) for implemented behavior and thread/platform boundaries.
