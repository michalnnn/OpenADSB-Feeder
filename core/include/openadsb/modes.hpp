#pragma once

#include "openadsb/cpr.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace openadsb {

enum class VelocitySpeedType {
    GroundSpeed,
    IndicatedAirspeed,
    TrueAirspeed,
};

enum class VelocityDirectionReference {
    TrueNorth,
    MagneticNorth,
};

enum class VerticalRateSource {
    Gnss,
    Barometric,
};

struct AirborneVelocity {
    std::uint8_t subtype{};
    std::uint8_t navigation_uncertainty_category{};
    std::optional<double> east_west_knots;
    std::optional<double> north_south_knots;
    std::optional<double> speed_knots;
    std::optional<double> direction_degrees;
    std::optional<VelocitySpeedType> speed_type;
    std::optional<VelocityDirectionReference> direction_reference;
    std::optional<std::int32_t> vertical_rate_feet_per_minute;
    std::optional<VerticalRateSource> vertical_rate_source;
    std::optional<double> gnss_minus_baro_altitude_feet;
};

struct Df17Message {
    std::uint32_t icao_address{};
    std::uint8_t type_code{};
    std::uint64_t received_at_ms{};
    std::optional<std::string> callsign;
    std::optional<std::int32_t> barometric_altitude_feet;
    std::optional<EncodedAirborneCpr> airborne_cpr;
    std::optional<EncodedSurfaceCpr> surface_cpr;
    std::optional<double> surface_ground_speed_knots;
    bool surface_ground_speed_is_lower_bound{};
    std::optional<double> surface_ground_track_degrees;
    std::optional<AirborneVelocity> airborne_velocity;
};

// Returns the 24-bit Mode S polynomial remainder (syndrome) over all 112 bits.
std::uint32_t modeSCrcSyndrome(const std::array<std::uint8_t, 14>& frame) noexcept;

// Decodes a 112-bit DF17 extended squitter only when its explicit CRC is valid.
// Callsign is populated for identification type codes 1 through 4. Q-bit
// altitude and raw airborne CPR fields are populated for type codes 9 through
// 18. Airborne velocity subtypes 1 through 4 are decoded for type code 19.
// received_at_ms must come from the same clock domain for paired CPR frames.
std::optional<Df17Message> decodeDf17(
    const std::array<std::uint8_t, 14>& frame,
    std::uint64_t received_at_ms);

} // namespace openadsb
