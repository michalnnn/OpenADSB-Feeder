#include "openadsb/modes.hpp"

#include <cmath>

namespace openadsb {
namespace {

constexpr std::uint32_t kModeSPolynomial = 0xFFF409;

std::uint8_t sixBitValue(const std::array<std::uint8_t, 14>& frame, std::size_t start_bit) noexcept {
    std::uint8_t value = 0;
    for (std::size_t bit = 0; bit < 6; ++bit) {
        const auto absolute_bit = start_bit + bit;
        const auto byte = frame[absolute_bit / 8];
        const auto shift = 7 - (absolute_bit % 8);
        value = static_cast<std::uint8_t>((value << 1) | ((byte >> shift) & 1U));
    }
    return value;
}

std::optional<char> decodeCallsignCharacter(std::uint8_t value) noexcept {
    if (value == 0 || value == 32) {
        return ' ';
    }
    if (value >= 1 && value <= 26) {
        return static_cast<char>('A' + value - 1);
    }
    if (value >= 48 && value <= 57) {
        return static_cast<char>('0' + value - 48);
    }
    return std::nullopt;
}

std::optional<double> decodeSurfaceMovement(std::uint32_t movement) noexcept {
    if (movement == 0 || movement > 124) return std::nullopt;
    if (movement == 1) return 0.0;
    if (movement <= 8) return static_cast<double>(movement - 1U) * 0.125;
    if (movement <= 12) return 1.0 + static_cast<double>(movement - 9U) * 0.25;
    if (movement <= 38) return 2.0 + static_cast<double>(movement - 13U) * 0.5;
    if (movement <= 93) return 15.0 + static_cast<double>(movement - 39U);
    if (movement <= 108) return 70.0 + static_cast<double>(movement - 94U) * 2.0;
    if (movement <= 123) return 100.0 + static_cast<double>(movement - 109U) * 5.0;
    return 175.0;
}

std::optional<std::string> decodeCallsign(const std::array<std::uint8_t, 14>& frame) {
    std::string callsign;
    callsign.reserve(8);
    for (std::size_t index = 0; index < 8; ++index) {
        const auto character = decodeCallsignCharacter(sixBitValue(frame, 40 + index * 6));
        if (!character) {
            return std::nullopt;
        }
        callsign.push_back(*character);
    }
    while (!callsign.empty() && callsign.back() == ' ') {
        callsign.pop_back();
    }
    if (callsign.empty()) {
        return std::nullopt;
    }
    return callsign;
}

std::uint32_t extractBits(const std::array<std::uint8_t, 14>& frame,
                          std::size_t first_bit,
                          std::size_t bit_count) noexcept {
    std::uint32_t value = 0;
    for (std::size_t index = 0; index < bit_count; ++index) {
        const auto absolute_bit = first_bit + index;
        const auto shift = 7U - static_cast<unsigned int>(absolute_bit % 8U);
        value = (value << 1U) | ((frame[absolute_bit / 8U] >> shift) & 1U);
    }
    return value;
}

AirborneVelocity decodeAirborneVelocity(const std::array<std::uint8_t, 14>& frame,
                                        std::uint8_t subtype) noexcept {
    AirborneVelocity velocity;
    velocity.subtype = subtype;
    velocity.navigation_uncertainty_category = static_cast<std::uint8_t>(extractBits(frame, 42, 3));

    const auto vertical_rate_raw = extractBits(frame, 69, 9);
    if (vertical_rate_raw != 0) {
        const auto magnitude = static_cast<std::int32_t>((vertical_rate_raw - 1U) * 64U);
        const bool descending = extractBits(frame, 68, 1) != 0;
        velocity.vertical_rate_feet_per_minute = descending ? -magnitude : magnitude;
        velocity.vertical_rate_source = extractBits(frame, 67, 1) != 0
            ? VerticalRateSource::Barometric
            : VerticalRateSource::Gnss;
    }

    const auto altitude_difference_raw = extractBits(frame, 81, 7);
    if (altitude_difference_raw != 0 && altitude_difference_raw != 0x7FU) {
        const auto magnitude = static_cast<double>(altitude_difference_raw - 1U) * 25.0;
        const bool gnss_below_baro = extractBits(frame, 80, 1) != 0;
        velocity.gnss_minus_baro_altitude_feet = gnss_below_baro ? -magnitude : magnitude;
    }

    if (subtype == 1 || subtype == 2) {
        const double resolution = subtype == 1 ? 1.0 : 4.0;
        const auto east_west_raw = extractBits(frame, 46, 10);
        const auto north_south_raw = extractBits(frame, 57, 10);
        if (east_west_raw != 0) {
            const auto magnitude = static_cast<double>(east_west_raw - 1U) * resolution;
            velocity.east_west_knots = extractBits(frame, 45, 1) != 0 ? -magnitude : magnitude;
        }
        if (north_south_raw != 0) {
            const auto magnitude = static_cast<double>(north_south_raw - 1U) * resolution;
            velocity.north_south_knots = extractBits(frame, 56, 1) != 0 ? -magnitude : magnitude;
        }
        velocity.speed_type = VelocitySpeedType::GroundSpeed;
        velocity.direction_reference = VelocityDirectionReference::TrueNorth;
        if (velocity.east_west_knots && velocity.north_south_knots) {
            const auto speed = std::hypot(*velocity.east_west_knots, *velocity.north_south_knots);
            velocity.speed_knots = speed;
            if (speed > 0.0) {
                auto direction = std::atan2(*velocity.east_west_knots,
                                            *velocity.north_south_knots) * 180.0 / std::acos(-1.0);
                if (direction < 0.0) direction += 360.0;
                velocity.direction_degrees = direction;
            }
        }
    } else if (subtype == 3 || subtype == 4) {
        const bool heading_available = extractBits(frame, 45, 1) != 0;
        const auto heading_raw = extractBits(frame, 46, 10);
        if (heading_available) {
            velocity.direction_degrees = static_cast<double>(heading_raw) * 360.0 / 1024.0;
            velocity.direction_reference = VelocityDirectionReference::MagneticNorth;
        }
        const bool true_airspeed = extractBits(frame, 56, 1) != 0;
        velocity.speed_type = true_airspeed
            ? VelocitySpeedType::TrueAirspeed
            : VelocitySpeedType::IndicatedAirspeed;
        const auto airspeed_raw = extractBits(frame, 57, 10);
        if (airspeed_raw != 0) {
            const double resolution = subtype == 3 ? 1.0 : 4.0;
            velocity.speed_knots = static_cast<double>(airspeed_raw - 1U) * resolution;
        }
    }
    return velocity;
}

} // namespace

std::uint32_t modeSCrcSyndrome(const std::array<std::uint8_t, 14>& frame) noexcept {
    std::uint32_t remainder = 0;
    for (const auto byte : frame) {
        for (int bit = 7; bit >= 0; --bit) {
            const auto input_bit = static_cast<std::uint32_t>((byte >> bit) & 1U);
            const auto feedback = ((remainder >> 23) & 1U) ^ input_bit;
            remainder = (remainder << 1) & 0xFFFFFFU;
            if (feedback != 0) {
                remainder ^= kModeSPolynomial;
            }
        }
    }
    return remainder;
}

std::optional<Df17Message> decodeDf17(
    const std::array<std::uint8_t, 14>& frame,
    std::uint64_t received_at_ms) {
    const auto downlink_format = static_cast<std::uint8_t>(frame[0] >> 3);
    if (downlink_format != 17 || modeSCrcSyndrome(frame) != 0) {
        return std::nullopt;
    }

    const auto type_code = static_cast<std::uint8_t>(frame[4] >> 3);
    Df17Message message;
    message.icao_address = (static_cast<std::uint32_t>(frame[1]) << 16) |
        (static_cast<std::uint32_t>(frame[2]) << 8) | frame[3];
    message.type_code = type_code;
    message.received_at_ms = received_at_ms;
    if (type_code >= 1 && type_code <= 4) {
        message.callsign = decodeCallsign(frame);
    }
    if (type_code >= 9 && type_code <= 18) {
        const auto altitude_code = (static_cast<std::uint32_t>(frame[5]) << 4) | (frame[6] >> 4);
        // The M bit selects metric encoding. The 25 ft Q-bit formula below is
        // valid only for the non-metric (M=0), Q=1 form.
        if ((altitude_code & 0x40U) == 0 && (altitude_code & 0x10U) != 0) {
            const auto altitude_25ft_units = ((altitude_code & 0x0FE0U) >> 1) | (altitude_code & 0x000FU);
            message.barometric_altitude_feet = static_cast<std::int32_t>(altitude_25ft_units * 25U) - 1000;
        }

        const auto latitude_cpr = (static_cast<std::uint32_t>(frame[6] & 0x03U) << 15) |
            (static_cast<std::uint32_t>(frame[7]) << 7) | (frame[8] >> 1);
        const auto longitude_cpr = (static_cast<std::uint32_t>(frame[8] & 0x01U) << 16) |
            (static_cast<std::uint32_t>(frame[9]) << 8) | frame[10];
        message.airborne_cpr = EncodedAirborneCpr{
            (frame[6] & 0x04U) != 0,
            latitude_cpr,
            longitude_cpr,
            received_at_ms,
        };
    }
    if (type_code >= 5 && type_code <= 8) {
        const auto movement = extractBits(frame, 37, 7);
        message.surface_ground_speed_knots = decodeSurfaceMovement(movement);
        message.surface_ground_speed_is_lower_bound = movement == 124;
        const bool track_available = extractBits(frame, 44, 1) != 0;
        if (track_available) {
            const auto track = extractBits(frame, 45, 7);
            message.surface_ground_track_degrees = static_cast<double>(track) * 360.0 / 128.0;
        }
        message.surface_cpr = EncodedSurfaceCpr{
            extractBits(frame, 53, 1) != 0,
            extractBits(frame, 54, 17),
            extractBits(frame, 71, 17),
            received_at_ms,
        };
    }
    if (type_code == 19) {
        const auto subtype = static_cast<std::uint8_t>(frame[4] & 0x07U);
        if (subtype >= 1 && subtype <= 4) {
            message.airborne_velocity = decodeAirborneVelocity(frame, subtype);
        }
    }
    return message;
}

} // namespace openadsb
