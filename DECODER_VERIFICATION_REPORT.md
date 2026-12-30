# Decoder verification report — Etapa 1.4

## Status

- **IMPLEMENTED:** DF17 explicit CRC validation, selected type-code fields, airborne/surface CPR, selected altitude, TC19 velocity subtypes and a bounded in-memory tracker are present in the C++ source.
- **Static review:** `core/src/modes.cpp`, `core/src/cpr.cpp`, `core/src/aircraft_tracker.cpp` and their public headers were read against the independent references below.
- **TESTED:** no C++ decoder assertion ran in Etapa 1.4. CMake, CTest and a C++ compiler are missing.
- **HARDWARE VERIFIED:** no; no SDR backend is present.

## Reviewed behavior and limits

| Area | Source review | Runtime evidence |
|---|---|---|
| DF17 / CRC / ICAO | Decoder requires DF=17 and a zero 24-bit syndrome before returning a message. The ICAO field is extracted from the three address bytes. | KLM1023 and bad-parity vectors exist in `tests/core/station_location_tests.cpp`; NOT RUN. |
| Identification | Six-bit character codes are mapped to A–Z, 0–9 and spaces; unsupported symbols suppress the callsign. | Published KLM1023 vector exists; NOT RUN. |
| Airborne position and altitude | Type codes 9–18 extract raw CPR. The 25 ft equation is used only for M=0/Q=1; metric M=1 and other altitude encodings are left unavailable. | Known even/odd CPR vector and metric-M rejection exist; NOT RUN. |
| Global airborne CPR | Parity order, 17-bit range, NLZ equality, newest-frame selection and a 10,000 ms pair limit are checked. | Published `52.2572021484375, 3.91937255859375` vector and stale/reversed cases exist; NOT RUN. |
| Surface fields and CPR | Type codes 5–8 expose valid movement codes, track and raw CPR. Global ambiguity uses the nearest reference-based candidate. The selected hemisphere's even/odd NL equality and longitude index now use that hemisphere's latitude values. | Published northern vector and a southern hemisphere regression exist; NOT RUN. |
| TC19 | Subtypes 1/2 decode east/west and north/south ground components at 1/4 kt resolution; 3/4 decode IAS/TAS and heading at 1/4 kt resolution. Vertical rate, source, altitude difference and NACv are represented separately. | Published subtype 1 and 3 examples and subtype 2/4 scale assertions exist; NOT RUN. |
| Tracker validation | ICAO, callsign, CPR, altitude, surface movement/track, TC19 subtype, finite values, encoded speed limits, vertical rate/source and timestamps are checked. Capacity, history, order and expiration are bounded. | Existing tracker assertions and Etapa 1.4 regression assertions exist; NOT RUN. |

Reference pages used: [airborne position and Q/M altitude encoding](https://mode-s.org/1090mhz/content/ads-b/3-airborne-position.html), [surface position](https://mode-s.org/1090mhz/content/ads-b/4-surface-position.html), and [airborne velocity](https://mode-s.org/1090mhz/content/ads-b/5-airborne-velocity.html). The published velocity chapter documents subtype 1/2 component scales, subtype 3/4 speed scales, the vertical rate equation and 25 ft GNSS/barometric difference field. Its highest finite 7-bit difference code is 126, giving `(126 - 1) × 25 = 3,125 ft`; code 127 is unavailable/reserved.

The Q-bit altitude equation is `25 × N - 1000 ft`, with the 11-bit N field topping out at 2047, so this code path spans -1,000 through 50,175 ft. Higher barometric altitudes use the separate 100 ft/Gillham form, which this decoder does not claim to support.

## Etapa 1.4 corrections

1. **MEDIUM — tracker accepted an impossible TC19 GNSS/barometric difference.** `validMessage` allowed 3,150 ft, but the encoded field can represent at most 3,125 ft. The bound is now 3,125 ft and a 3,150 ft rejection assertion was added.
2. **MEDIUM — southern surface CPR used northern NL values in the longitude index.** The code selected a southern latitude near the end, but retained NL values calculated from the northern aliases. The reference-based decoder now checks both CPR parity latitudes and calculates the longitude index independently for each hemisphere candidate. A synthetic pair encoded for approximately `(-37.5°, 20°)` distinguishes southern NL=47 from northern alias NL=36.
3. **LOW — a regression assertion could dereference an empty optional.** The overrange velocity test previously copied `*decoded_ground_velocity` without guarding the optional. It now runs only when the independent decoder vector produced a velocity object.

These corrections are **IMPLEMENTED**, but their C++ regression tests are **NOT RUN** because the toolchain is unavailable. The southern surface vector's expected coordinate was calculated from published surface grid equations and encoded fields, not observed from this implementation. No claim is made that the decoder or corrected tracker compiles.

## Remaining unsupported scope

DF18 and other downlink formats, DF17 emergency/squawk, broader surveillance fields, type codes 20–22, the 100 ft/Gillham altitude path and NIC/NAC/SIL quality metadata are not implemented. CPR reference selection still depends on a valid nearby station reference for surface messages. There is no clock synchronization, RF timing/carrier recovery or receiver hardware path.
