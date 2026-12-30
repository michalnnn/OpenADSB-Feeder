# Public headers

`station_location.hpp` models station coordinates, source, optional accuracy and user verification and provides validation/distance/bearing operations. `modes.hpp` validates and extracts implemented DF17 identification, airborne and surface position fields and TC19 velocity fields; `cpr.hpp` resolves recent global airborne CPR pairs and reference-based surface CPR; `aircraft_tracker.hpp` stores bounded aircraft state; `iq_demodulator.hpp` converts interleaved unsigned IQ and extracts CRC-valid 112-bit DF17 from 2 MS/s complex sample blocks; `receiver_pipeline.hpp` connects those decoded messages to the common tracker model. These APIs have deterministic source tests; build verification is still outstanding.

Headers in this directory must not depend on Android, USB, Qt, JNI or socket types.
