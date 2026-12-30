# ADS-B decoder report

## Implemented source

The portable core currently accepts DF17 only when the explicit 24-bit Mode S CRC syndrome is zero.

- Type codes 1–4: callsign characters when all eight codes are recognized.
- Type codes 9–18: raw even/odd airborne CPR and Q-bit barometric altitude when the non-metric form is available. The 25 ft Q-bit equation is not applied when the M bit selects metric encoding.
- Type codes 5–8: raw surface CPR, surface movement speed when encoded, the movement 124 lower-bound marker, and surface track when available.
- Type code 19 subtypes 1–4: east/west and north/south ground velocity or airspeed/heading, derived speed/direction, vertical rate/source, GNSS-minus-baro difference and the 3-bit NACv field.
- Global airborne CPR and reference-based surface CPR. Surface pairs use the nearest latitude/longitude ambiguity solution to the supplied reference and default to a 10-second pair age.
- Tracker stores decoded position, source, altitude, surface speed/course and TC19 fields. Setting or correcting a surface reference recomputes buffered CPR; an equal-time corrected surface fix replaces its matching history point.

## Source tests and independent references

The C++ test source contains the KLM1023 identification vector, published airborne CPR coordinates and fields, the worked surface example from [The 1090 MHz Riddle — surface position](https://mode-s.org/1090mhz/content/ads-b/4-surface-position.html), and the airborne velocity examples from [The 1090 MHz Riddle — airborne velocity](https://mode-s.org/1090mhz/content/ads-b/5-airborne-velocity.html). Tests also cover reserved TC19 subtype handling, subtype scaling, stale/reversed airborne CPR, surface age boundaries, invalid references, tracker handoff and delayed/corrected surface reference.

**TESTED: no.** These are independent assertions in `tests/core/station_location_tests.cpp`; CMake and C++ compiler are missing, so none of the C++ assertions ran. No DF17 value is reported as runtime-verified.

## Not implemented

This is not a full ADS-B or Mode S decoder. DF18, other downlink formats, emergency/squawk, surveillance status, NIC/NAC/SIL and broader altitude encodings remain unimplemented. IQ timing/carrier recovery and hardware reception are also outside this decoder.

## Files and licensing

Relevant source: `core/src/modes.cpp`, `core/src/cpr.cpp`, `core/src/aircraft_tracker.cpp` and the corresponding public headers. Tests: `tests/core/station_location_tests.cpp`. No decoder dependency was added. The MIT project license is unchanged; the BSD-3-Clause fixture notice is separate.

