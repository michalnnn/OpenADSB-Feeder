#pragma once

#include <optional>
#include <string>

namespace openadsb {

enum class LocationSource {
    Manual,
    DeviceGps,
    MapSelection,
    SystemLocation,
};

struct Coordinates {
    double latitude_degrees{};
    double longitude_degrees{};
    std::optional<double> altitude_meters;
};

struct StationLocation {
    std::string name;
    std::string description;
    Coordinates coordinates;
    LocationSource source{LocationSource::Manual};
    std::optional<double> horizontal_accuracy_meters;
    bool user_verified{false};
};

enum class LocationValidationError {
    LatitudeNotFinite,
    LatitudeOutOfRange,
    LongitudeNotFinite,
    LongitudeOutOfRange,
    AltitudeNotFinite,
    AccuracyNotFinite,
    AccuracyNegative,
};

// Returns no error only when all supplied numeric values are finite and in range.
std::optional<LocationValidationError> validate(const StationLocation& location) noexcept;

// Returns nullopt if either coordinate pair is invalid. Altitude is ignored.
std::optional<double> distanceMeters(const Coordinates& from, const Coordinates& to) noexcept;

// Initial great-circle bearing in degrees clockwise from north. Returns nullopt
// for invalid coordinates or coincident/antipodal points, where bearing is undefined.
std::optional<double> initialBearingDegrees(const Coordinates& from, const Coordinates& to) noexcept;

} // namespace openadsb
