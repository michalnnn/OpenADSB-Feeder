#include "openadsb/station_location.hpp"

#include <algorithm>
#include <cmath>

namespace openadsb {
namespace {

constexpr double kEarthMeanRadiusMeters = 6371008.8;
constexpr double kDegreesToRadians = 0.01745329251994329576923690768489;
constexpr double kRadiansToDegrees = 57.295779513082320876798154814105;

bool validCoordinates(const Coordinates& coordinates) noexcept {
    return std::isfinite(coordinates.latitude_degrees) &&
           coordinates.latitude_degrees >= -90.0 && coordinates.latitude_degrees <= 90.0 &&
           std::isfinite(coordinates.longitude_degrees) &&
           coordinates.longitude_degrees >= -180.0 && coordinates.longitude_degrees <= 180.0;
}

} // namespace

std::optional<LocationValidationError> validate(const StationLocation& location) noexcept {
    const auto& coordinates = location.coordinates;
    if (!std::isfinite(coordinates.latitude_degrees)) {
        return LocationValidationError::LatitudeNotFinite;
    }
    if (coordinates.latitude_degrees < -90.0 || coordinates.latitude_degrees > 90.0) {
        return LocationValidationError::LatitudeOutOfRange;
    }
    if (!std::isfinite(coordinates.longitude_degrees)) {
        return LocationValidationError::LongitudeNotFinite;
    }
    if (coordinates.longitude_degrees < -180.0 || coordinates.longitude_degrees > 180.0) {
        return LocationValidationError::LongitudeOutOfRange;
    }
    if (coordinates.altitude_meters && !std::isfinite(*coordinates.altitude_meters)) {
        return LocationValidationError::AltitudeNotFinite;
    }
    if (location.horizontal_accuracy_meters) {
        if (!std::isfinite(*location.horizontal_accuracy_meters)) {
            return LocationValidationError::AccuracyNotFinite;
        }
        if (*location.horizontal_accuracy_meters < 0.0) {
            return LocationValidationError::AccuracyNegative;
        }
    }
    return std::nullopt;
}

std::optional<double> distanceMeters(const Coordinates& from, const Coordinates& to) noexcept {
    if (!validCoordinates(from) || !validCoordinates(to)) {
        return std::nullopt;
    }

    const double from_latitude = from.latitude_degrees * kDegreesToRadians;
    const double to_latitude = to.latitude_degrees * kDegreesToRadians;
    const double latitude_delta = (to.latitude_degrees - from.latitude_degrees) * kDegreesToRadians;
    const double longitude_delta = (to.longitude_degrees - from.longitude_degrees) * kDegreesToRadians;
    const double sin_latitude = std::sin(latitude_delta / 2.0);
    const double sin_longitude = std::sin(longitude_delta / 2.0);
    const double haversine = sin_latitude * sin_latitude +
        std::cos(from_latitude) * std::cos(to_latitude) * sin_longitude * sin_longitude;
    const double central_angle = 2.0 * std::asin(std::sqrt(std::clamp(haversine, 0.0, 1.0)));
    return kEarthMeanRadiusMeters * central_angle;
}

std::optional<double> initialBearingDegrees(const Coordinates& from, const Coordinates& to) noexcept {
    if (!validCoordinates(from) || !validCoordinates(to)) {
        return std::nullopt;
    }

    const double from_latitude = from.latitude_degrees * kDegreesToRadians;
    const double to_latitude = to.latitude_degrees * kDegreesToRadians;
    const double longitude_delta = (to.longitude_degrees - from.longitude_degrees) * kDegreesToRadians;
    const double y = std::sin(longitude_delta) * std::cos(to_latitude);
    const double x = std::cos(from_latitude) * std::sin(to_latitude) -
        std::sin(from_latitude) * std::cos(to_latitude) * std::cos(longitude_delta);
    if (std::hypot(x, y) <= 1e-15) {
        return std::nullopt;
    }

    const double bearing = std::atan2(y, x) * kRadiansToDegrees;
    return std::fmod(bearing + 360.0, 360.0);
}

} // namespace openadsb
