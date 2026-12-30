#include "openadsb/cpr.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace openadsb {
namespace {

constexpr std::uint32_t kCprScale = 1U << 17;
constexpr std::uint64_t kMaxCprPairAgeMs = 10000;
constexpr double kDegreesToRadians = 0.01745329251994329576923690768489;

double positiveModulo(double value, double divisor) noexcept {
    return value - divisor * std::floor(value / divisor);
}

int longitudeZoneCount(double latitude_degrees) noexcept {
    const double absolute_latitude = std::abs(latitude_degrees);
    if (absolute_latitude >= 87.0) {
        return 1;
    }
    const double cosine = std::cos(absolute_latitude * kDegreesToRadians);
    const double ratio = (1.0 - std::cos(6.0 * kDegreesToRadians)) / (cosine * cosine);
    const double argument = std::clamp(1.0 - ratio, -1.0, 1.0);
    const double zones = std::floor((2.0 * std::acos(-1.0)) / std::acos(argument));
    return std::clamp(static_cast<int>(zones), 1, 59);
}

} // namespace

std::optional<AirborneCprPosition> decodeGlobalAirborneCpr(
    const EncodedAirborneCpr& even,
    const EncodedAirborneCpr& odd) noexcept {
    if (even.odd_frame || !odd.odd_frame ||
        even.latitude_cpr >= kCprScale || even.longitude_cpr >= kCprScale ||
        odd.latitude_cpr >= kCprScale || odd.longitude_cpr >= kCprScale) {
        return std::nullopt;
    }

    const auto oldest_timestamp = std::min(even.received_at_ms, odd.received_at_ms);
    const auto newest_timestamp = std::max(even.received_at_ms, odd.received_at_ms);
    if (newest_timestamp - oldest_timestamp > kMaxCprPairAgeMs) {
        return std::nullopt;
    }

    const double even_latitude_fraction = static_cast<double>(even.latitude_cpr) / kCprScale;
    const double odd_latitude_fraction = static_cast<double>(odd.latitude_cpr) / kCprScale;
    const double even_longitude_fraction = static_cast<double>(even.longitude_cpr) / kCprScale;
    const double odd_longitude_fraction = static_cast<double>(odd.longitude_cpr) / kCprScale;

    const double latitude_index = std::floor(
        59.0 * even_latitude_fraction - 60.0 * odd_latitude_fraction + 0.5);
    double even_latitude = 6.0 * (positiveModulo(latitude_index, 60.0) + even_latitude_fraction);
    double odd_latitude = (360.0 / 59.0) * (positiveModulo(latitude_index, 59.0) + odd_latitude_fraction);
    if (even_latitude >= 270.0) even_latitude -= 360.0;
    if (odd_latitude >= 270.0) odd_latitude -= 360.0;

    const auto even_zones = longitudeZoneCount(even_latitude);
    const auto odd_zones = longitudeZoneCount(odd_latitude);
    if (even_zones != odd_zones) {
        return std::nullopt;
    }

    const bool use_odd = odd.received_at_ms > even.received_at_ms;
    const double latitude = use_odd ? odd_latitude : even_latitude;
    const int longitude_zones = std::max(longitudeZoneCount(latitude) - (use_odd ? 1 : 0), 1);
    const double longitude_index = std::floor(
        even_longitude_fraction * (even_zones - 1) - odd_longitude_fraction * even_zones + 0.5);
    const double longitude_fraction = use_odd ? odd_longitude_fraction : even_longitude_fraction;
    double longitude = (360.0 / longitude_zones) *
        (positiveModulo(longitude_index, static_cast<double>(longitude_zones)) + longitude_fraction);
    if (longitude >= 180.0) longitude -= 360.0;

    if (!std::isfinite(latitude) || !std::isfinite(longitude) ||
        latitude < -90.0 || latitude > 90.0 || longitude < -180.0 || longitude > 180.0) {
        return std::nullopt;
    }
    return AirborneCprPosition{latitude, longitude, newest_timestamp};
}

std::optional<SurfaceCprPosition> decodeGlobalSurfaceCpr(
    const EncodedSurfaceCpr& even,
    const EncodedSurfaceCpr& odd,
    const Coordinates& reference,
    std::uint64_t max_pair_age_ms) noexcept {
    if (even.odd_frame || !odd.odd_frame ||
        even.latitude_cpr >= kCprScale || even.longitude_cpr >= kCprScale ||
        odd.latitude_cpr >= kCprScale || odd.longitude_cpr >= kCprScale ||
        !std::isfinite(reference.latitude_degrees) ||
        !std::isfinite(reference.longitude_degrees) ||
        reference.latitude_degrees < -90.0 || reference.latitude_degrees > 90.0 ||
        reference.longitude_degrees < -180.0 || reference.longitude_degrees > 180.0) {
        return std::nullopt;
    }

    const auto oldest_timestamp = std::min(even.received_at_ms, odd.received_at_ms);
    const auto newest_timestamp = std::max(even.received_at_ms, odd.received_at_ms);
    if (newest_timestamp - oldest_timestamp > max_pair_age_ms) {
        return std::nullopt;
    }

    const double even_latitude_fraction = static_cast<double>(even.latitude_cpr) / kCprScale;
    const double odd_latitude_fraction = static_cast<double>(odd.latitude_cpr) / kCprScale;
    const double even_longitude_fraction = static_cast<double>(even.longitude_cpr) / kCprScale;
    const double odd_longitude_fraction = static_cast<double>(odd.longitude_cpr) / kCprScale;
    const double latitude_index = std::floor(
        59.0 * even_latitude_fraction - 60.0 * odd_latitude_fraction + 0.5);
    const double even_latitude = 1.5 * (positiveModulo(latitude_index, 60.0) + even_latitude_fraction);
    const double odd_latitude = (90.0 / 59.0) * (positiveModulo(latitude_index, 59.0) + odd_latitude_fraction);
    if (even_latitude < 0.0 || even_latitude > 90.0 ||
        odd_latitude < 0.0 || odd_latitude > 90.0) {
        return std::nullopt;
    }

    const bool use_odd = odd.received_at_ms > even.received_at_ms;
    const double selected_north_latitude = use_odd ? odd_latitude : even_latitude;
    const std::array<double, 2> latitude_candidates{
        selected_north_latitude,
        selected_north_latitude - 90.0,
    };
    double best_distance = std::numeric_limits<double>::infinity();
    std::optional<SurfaceCprPosition> best_position;
    for (const auto latitude : latitude_candidates) {
        const double hemisphere_offset = latitude < 0.0 ? -90.0 : 0.0;
        const double even_hemisphere_latitude = even_latitude + hemisphere_offset;
        const double odd_hemisphere_latitude = odd_latitude + hemisphere_offset;
        const auto even_zones = longitudeZoneCount(even_hemisphere_latitude);
        const auto odd_zones = longitudeZoneCount(odd_hemisphere_latitude);
        if (even_zones != odd_zones) {
            continue;
        }

        const auto selected_zones = use_odd ? odd_zones : even_zones;
        const int longitude_zones = std::max(selected_zones - (use_odd ? 1 : 0), 1);
        const double longitude_index = std::floor(
            even_longitude_fraction * (even_zones - 1) - odd_longitude_fraction * even_zones + 0.5);
        const double longitude_fraction = use_odd ? odd_longitude_fraction : even_longitude_fraction;
        const double longitude_base = (90.0 / longitude_zones) *
            (positiveModulo(longitude_index, static_cast<double>(longitude_zones)) + longitude_fraction);
        for (int quadrant = 0; quadrant < 4; ++quadrant) {
            double longitude = longitude_base + 90.0 * quadrant;
            if (longitude >= 180.0) longitude -= 360.0;
            const Coordinates candidate{latitude, longitude, std::nullopt};
            const auto distance = distanceMeters(reference, candidate);
            if (distance && *distance < best_distance) {
                best_distance = *distance;
                best_position = SurfaceCprPosition{latitude, longitude, newest_timestamp};
            }
        }
    }
    return best_position;
}

} // namespace openadsb
