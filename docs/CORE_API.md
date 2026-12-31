# OpenADSB Core API

## Implemented API

`openadsb/station_location.hpp` provides:

- `StationLocation`, with name/description, latitude, longitude, optional altitude, source, optional horizontal accuracy and explicit user-verification state.
- `validate`, which rejects non-finite/out-of-range latitude or longitude, non-finite altitude/accuracy and negative accuracy.
- `distanceMeters`, using the haversine formula and the mean Earth radius; altitude is not included.
- `initialBearingDegrees`, giving the initial great-circle bearing clockwise from north. It returns no value for invalid or coincident coordinates.

The API does not decide which location source is trusted and does not persist or silently replace locations. A caller must explicitly maintain `user_verified` and preserve source/accuracy metadata.

`sdr/include/openadsb/sdr/ISdrDevice.hpp` provides platform-neutral `ISdrBackend` and `ISdrDevice` contracts, device/config/sample values, lifecycle status and explicit error results. `RtlTcpDevice` is a project-authored concrete adapter for an independently run rtl_tcp TCP service. Device configuration requires either AGC on with no manual gain, or AGC off with an explicit finite manual gain. Sample overrun state is tri-valued; the rtl_tcp adapter reports Unknown because the protocol has no reliable overrun telemetry.

`openadsb/modes.hpp` provides `modeSCrcSyndrome` for a 112-bit frame and `decodeDf17`. The latter accepts only a DF17 frame with zero CRC syndrome and extracts the 24-bit ICAO address and type code. It extracts callsign characters for identification type codes 1–4 when all eight six-bit characters are recognized. For airborne position type codes 9–18 it extracts Q-bit barometric altitude when available and raw odd/even CPR latitude/longitude fields. Surface position type codes 5–8 expose surface movement, ground track and raw CPR fields. For type code 19 it decodes velocity subtypes 1–4, including ground-speed components/track or airspeed/magnetic heading, vertical rate/source, and GNSS-minus-baro altitude difference when those subfields are available. Reserved subtypes remain unsupported.

`openadsb/cpr.hpp` resolves recent even/odd airborne CPR pairs globally and surface CPR pairs against a nearby reference coordinate. Inputs must use the same millisecond clock domain, contain 17-bit coordinates and be no more than ten seconds apart by default. `openadsb/aircraft_tracker.hpp` provides a serialized, single-owner tracker with bounded aircraft count and per-aircraft position history. It rejects invalid and out-of-order input, retains callsign/altitude/position/velocity and surface movement fields, and re-resolves buffered surface pairs when a reference is configured. It returns snapshots sorted by ICAO address and can expire stale aircraft. Callers must provide synchronization when sharing a tracker across threads. The C++ tests include public known position and velocity examples and tracker cases; Windows CTest ran these suites in Etapa 2.2.

`openadsb/iq_demodulator.hpp` converts interleaved unsigned 8-bit I/Q bytes to normalized complex samples and runs a streaming magnitude-based detector for exactly 2 MS/s. It checks the four-pulse Mode S preamble, slices 112 PPM bits, validates DF17 CRC through `decodeDf17`, carries incomplete tails across adjacent sample-indexed blocks and drops buffered data across sample gaps. It returns each decoded message with its first sample index. This stage assumes sample rate and symbol timing are already correct; it does not include resampling, carrier/timing recovery, gain control or a device backend. Synthetic pulse vectors cover block splitting and CRC rejection; the C++ regression suite was built and run by Windows CTest in Etapa 2.2.

`openadsb/receiver_pipeline.hpp` joins sample conversion and DF17 demodulation to `AircraftTracker`. It returns each decoded frame together with its tracker update status, exposes a sorted aircraft snapshot, rejects malformed interleaved byte pairs, non-finite complex samples and overflowing sample-index ranges, and resets partial stream state on malformed input. `clear()` also drops tracker state for a new file replay. The caller still owns the hardware source and synchronization.

## Boundaries

Core public headers do not depend on Android, Qt, USB, JNI, sockets or a database. Geodetic calculations are synchronous and stateless. The SDR interface expects a backend to document its serialization and blocking behavior. `RtlTcpDevice` is implemented and tested against a loopback fake service; it is not a direct USB or hardware backend.

## Not implemented

Broader Mode S frame support, DF18, emergency/squawk fields, event queues, database/service API, protocol outputs and map data remain planned. The tracker accepts parsed DF17 values only; no live receiver or complete decoder capability is claimed by this API.

## Build and tests

See [BUILDING.md](../BUILDING.md). Station tests are deterministic and require no SDR device or external test framework.
