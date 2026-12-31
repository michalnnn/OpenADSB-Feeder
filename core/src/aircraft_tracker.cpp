#include "openadsb/aircraft_tracker.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <utility>

namespace openadsb {
namespace {

constexpr std::uint32_t kMaxIcaoAddress = 0xFFFFFFU;
constexpr std::uint32_t kMaxCprValue = 1U << 17;
constexpr std::int32_t kMinQBitAltitudeFeet = -1000;
constexpr std::int32_t kMaxQBitAltitudeFeet = 50175;

bool validCallsign(const std::string& callsign) noexcept {
    if (callsign.empty() || callsign.size() > 8) {
        return false;
    }
    return std::all_of(callsign.begin(), callsign.end(), [](unsigned char character) {
        return (character >= 'A' && character <= 'Z') ||
               (character >= '0' && character <= '9') || character == ' ';
    });
}

bool validMessage(const Df17Message& message) noexcept {
    if (message.icao_address == 0 || message.icao_address > kMaxIcaoAddress || message.type_code > 31) {
        return false;
    }
    if (message.callsign && !validCallsign(*message.callsign)) {
        return false;
    }
    if (message.callsign && (message.type_code < 1 || message.type_code > 4)) {
        return false;
    }
    if (message.barometric_altitude_feet) {
        if (message.type_code < 9 || message.type_code > 18 ||
            *message.barometric_altitude_feet < kMinQBitAltitudeFeet ||
            *message.barometric_altitude_feet > kMaxQBitAltitudeFeet) {
            return false;
        }
    }
    if (message.airborne_cpr) {
        const auto& cpr = *message.airborne_cpr;
        if (cpr.received_at_ms != message.received_at_ms ||
            cpr.latitude_cpr >= kMaxCprValue || cpr.longitude_cpr >= kMaxCprValue ||
            (message.type_code < 9 || message.type_code > 18)) {
            return false;
        }
    }
    if (message.surface_cpr) {
        const auto& cpr = *message.surface_cpr;
        if (message.type_code < 5 || message.type_code > 8 ||
            cpr.received_at_ms != message.received_at_ms ||
            cpr.latitude_cpr >= kMaxCprValue || cpr.longitude_cpr >= kMaxCprValue) {
            return false;
        }
    }
    if ((message.surface_ground_speed_knots || message.surface_ground_speed_is_lower_bound ||
         message.surface_ground_track_degrees) &&
        (message.type_code < 5 || message.type_code > 8)) {
        return false;
    }
    if (message.surface_ground_speed_knots &&
        (!std::isfinite(*message.surface_ground_speed_knots) ||
         *message.surface_ground_speed_knots < 0.0 || *message.surface_ground_speed_knots > 175.0 ||
         (message.surface_ground_speed_is_lower_bound && *message.surface_ground_speed_knots != 175.0))) {
        return false;
    }
    if (message.surface_ground_speed_is_lower_bound && !message.surface_ground_speed_knots) {
        return false;
    }
    if (message.surface_ground_track_degrees &&
        (!std::isfinite(*message.surface_ground_track_degrees) ||
         *message.surface_ground_track_degrees < 0.0 || *message.surface_ground_track_degrees >= 360.0)) {
        return false;
    }
    if (message.airborne_velocity) {
        const auto& velocity = *message.airborne_velocity;
        if (message.type_code != 19 || velocity.subtype < 1 || velocity.subtype > 4) {
            return false;
        }
        const bool ground_velocity = velocity.subtype <= 2;
        const bool four_knot_resolution = velocity.subtype == 2 || velocity.subtype == 4;
        const double max_component_knots = four_knot_resolution ? 4088.0 : 1022.0;
        const double max_speed_knots = ground_velocity
            ? std::hypot(max_component_knots, max_component_knots)
            : max_component_knots;
        const auto finiteOptional = [](const std::optional<double>& value) {
            return !value || std::isfinite(*value);
        };
        const bool valid_speed_type = velocity.speed_type &&
            (ground_velocity
                ? *velocity.speed_type == VelocitySpeedType::GroundSpeed
                : (*velocity.speed_type == VelocitySpeedType::IndicatedAirspeed ||
                   *velocity.speed_type == VelocitySpeedType::TrueAirspeed));
        const bool valid_direction_reference = ground_velocity
            ? velocity.direction_reference == VelocityDirectionReference::TrueNorth
            : (!velocity.direction_reference ||
               *velocity.direction_reference == VelocityDirectionReference::MagneticNorth);
        if (!finiteOptional(velocity.east_west_knots) ||
            !finiteOptional(velocity.north_south_knots) ||
            !finiteOptional(velocity.speed_knots) ||
            !finiteOptional(velocity.direction_degrees) ||
            !finiteOptional(velocity.gnss_minus_baro_altitude_feet) ||
            velocity.navigation_uncertainty_category > 7 || !valid_speed_type ||
            !valid_direction_reference ||
            (!ground_velocity && (velocity.east_west_knots || velocity.north_south_knots)) ||
            (ground_velocity && velocity.speed_knots &&
             (!velocity.east_west_knots || !velocity.north_south_knots)) ||
            (ground_velocity && velocity.direction_degrees &&
             (!velocity.east_west_knots || !velocity.north_south_knots)) ||
            (velocity.east_west_knots && std::abs(*velocity.east_west_knots) > max_component_knots) ||
            (velocity.north_south_knots && std::abs(*velocity.north_south_knots) > max_component_knots) ||
            (velocity.speed_knots &&
             (*velocity.speed_knots < 0.0 || *velocity.speed_knots > max_speed_knots)) ||
            (velocity.direction_degrees &&
             (*velocity.direction_degrees < 0.0 || *velocity.direction_degrees >= 360.0 ||
              (!ground_velocity &&
               velocity.direction_reference != VelocityDirectionReference::MagneticNorth))) ||
            (velocity.gnss_minus_baro_altitude_feet &&
             std::abs(*velocity.gnss_minus_baro_altitude_feet) > 3125.0) ||
            (velocity.vertical_rate_feet_per_minute &&
             std::abs(static_cast<std::int64_t>(*velocity.vertical_rate_feet_per_minute)) > 32640) ||
            (velocity.vertical_rate_feet_per_minute.has_value() !=
             velocity.vertical_rate_source.has_value())) {
            return false;
        }
    }
    return true;
}

} // namespace

AircraftTracker::AircraftTracker(std::size_t max_aircraft, std::size_t max_position_history)
    : max_aircraft_(max_aircraft), max_position_history_(max_position_history) {}

TrackerUpdateStatus AircraftTracker::ingest(const Df17Message& message) {
    if (!validMessage(message)) {
        return TrackerUpdateStatus::RejectedInvalid;
    }

    auto iterator = aircraft_.find(message.icao_address);
    if (iterator == aircraft_.end()) {
        if (aircraft_.size() >= max_aircraft_) {
            return TrackerUpdateStatus::CapacityReached;
        }
        TrackedAircraft tracked;
        tracked.state.icao_address = message.icao_address;
        iterator = aircraft_.emplace(message.icao_address, std::move(tracked)).first;
    } else if (message.received_at_ms < iterator->second.state.last_seen_ms) {
        return TrackerUpdateStatus::RejectedOutOfOrder;
    }

    auto& tracked = iterator->second;
    auto& aircraft = tracked.state;
    const auto updatePosition = [this, &aircraft](const AirborneCprPosition& position,
                                                  TrackedPositionSource source) {
        if (!aircraft.position || position.received_at_ms > aircraft.position->received_at_ms) {
            aircraft.position = position;
            aircraft.position_source = source;
            if (max_position_history_ != 0) {
                aircraft.position_history.push_back(position);
                if (aircraft.position_history.size() > max_position_history_) {
                    aircraft.position_history.erase(aircraft.position_history.begin());
                }
            }
        }
    };
    if (message.callsign) {
        aircraft.callsign = message.callsign;
    }
    if (message.barometric_altitude_feet) {
        aircraft.barometric_altitude_feet = message.barometric_altitude_feet;
    }
    if (message.airborne_velocity) {
        aircraft.airborne_velocity = message.airborne_velocity;
    }
    if (message.airborne_cpr) {
        auto& current_cpr = message.airborne_cpr->odd_frame ? tracked.odd_cpr : tracked.even_cpr;
        if (!current_cpr || message.airborne_cpr->received_at_ms > current_cpr->received_at_ms) {
            current_cpr = message.airborne_cpr;
        }
        if (tracked.even_cpr && tracked.odd_cpr) {
            const auto position = decodeGlobalAirborneCpr(*tracked.even_cpr, *tracked.odd_cpr);
            if (position) updatePosition(*position, TrackedPositionSource::Airborne);
        }
    }
    if (message.type_code >= 5 && message.type_code <= 8) {
        aircraft.surface_ground_speed_knots = message.surface_ground_speed_knots;
        aircraft.surface_ground_speed_is_lower_bound = message.surface_ground_speed_is_lower_bound;
        aircraft.surface_ground_track_degrees = message.surface_ground_track_degrees;
    }
    if (message.surface_cpr) {
        auto& current_cpr = message.surface_cpr->odd_frame
            ? tracked.odd_surface_cpr
            : tracked.even_surface_cpr;
        if (!current_cpr || message.surface_cpr->received_at_ms > current_cpr->received_at_ms) {
            current_cpr = message.surface_cpr;
        }
        if (surface_reference_ && tracked.even_surface_cpr && tracked.odd_surface_cpr) {
            const auto position = decodeGlobalSurfaceCpr(
                *tracked.even_surface_cpr, *tracked.odd_surface_cpr, *surface_reference_);
            if (position) updatePosition(*position, TrackedPositionSource::Surface);
        }
    }
    aircraft.last_seen_ms = message.received_at_ms;
    if (aircraft.valid_message_count != std::numeric_limits<std::uint64_t>::max()) {
        ++aircraft.valid_message_count;
    }
    return TrackerUpdateStatus::Accepted;
}

bool AircraftTracker::setSurfaceReferenceCoordinates(const Coordinates& reference) {
    if (!std::isfinite(reference.latitude_degrees) ||
        !std::isfinite(reference.longitude_degrees) ||
        reference.latitude_degrees < -90.0 || reference.latitude_degrees > 90.0 ||
        reference.longitude_degrees < -180.0 || reference.longitude_degrees > 180.0) {
        return false;
    }
    surface_reference_ = reference;
    for (auto& entry : aircraft_) {
        auto& tracked = entry.second;
        if (!tracked.even_surface_cpr || !tracked.odd_surface_cpr) {
            continue;
        }
        const auto position = decodeGlobalSurfaceCpr(
            *tracked.even_surface_cpr, *tracked.odd_surface_cpr, reference);
        if (!position || (tracked.state.position &&
                          (position->received_at_ms < tracked.state.position->received_at_ms ||
                           (position->received_at_ms == tracked.state.position->received_at_ms &&
                            tracked.state.position_source != TrackedPositionSource::Surface)))) {
            continue;
        }
        if (tracked.state.position && position->received_at_ms == tracked.state.position->received_at_ms &&
            position->latitude_degrees == tracked.state.position->latitude_degrees &&
            position->longitude_degrees == tracked.state.position->longitude_degrees) {
            continue;
        }
        tracked.state.position = *position;
        tracked.state.position_source = TrackedPositionSource::Surface;
        if (max_position_history_ != 0) {
            auto& history = tracked.state.position_history;
            if (!history.empty() && history.back().received_at_ms == position->received_at_ms) {
                history.back() = *position;
            } else {
                history.push_back(*position);
            }
            if (history.size() > max_position_history_) {
                history.erase(history.begin());
            }
        }
    }
    return true;
}

std::optional<AircraftState> AircraftTracker::find(std::uint32_t icao_address) const {
    const auto iterator = aircraft_.find(icao_address);
    return iterator == aircraft_.end()
        ? std::nullopt
        : std::optional<AircraftState>{iterator->second.state};
}

std::vector<AircraftState> AircraftTracker::snapshot() const {
    std::vector<AircraftState> result;
    result.reserve(aircraft_.size());
    for (const auto& entry : aircraft_) {
        result.push_back(entry.second.state);
    }
    std::sort(result.begin(), result.end(), [](const AircraftState& left, const AircraftState& right) {
        return left.icao_address < right.icao_address;
    });
    return result;
}

std::vector<AircraftSummary> AircraftTracker::summarySnapshot(std::size_t max_aircraft) const {
    std::vector<const AircraftState*> ordered;
    ordered.reserve(aircraft_.size());
    for (const auto& entry : aircraft_) {
        ordered.push_back(&entry.second.state);
    }
    std::sort(ordered.begin(), ordered.end(), [](const AircraftState* left, const AircraftState* right) {
        if (left->last_seen_ms != right->last_seen_ms) {
            return left->last_seen_ms > right->last_seen_ms;
        }
        return left->icao_address < right->icao_address;
    });

    const auto count = std::min(max_aircraft, ordered.size());
    std::vector<AircraftSummary> result;
    result.reserve(count);
    for (std::size_t index = 0; index < count; ++index) {
        const auto& state = *ordered[index];
        result.push_back(AircraftSummary{
            state.icao_address,
            state.callsign,
            state.barometric_altitude_feet,
            state.airborne_velocity,
            state.position,
            state.position_source,
            state.surface_ground_speed_knots,
            state.surface_ground_speed_is_lower_bound,
            state.surface_ground_track_degrees,
            state.last_seen_ms,
            state.valid_message_count,
        });
    }
    return result;
}

std::size_t AircraftTracker::expireStale(std::uint64_t now_ms, std::uint64_t timeout_ms) {
    const auto previous_size = aircraft_.size();
    for (auto iterator = aircraft_.begin(); iterator != aircraft_.end();) {
        const auto last_seen = iterator->second.state.last_seen_ms;
        if (now_ms >= last_seen && now_ms - last_seen >= timeout_ms) {
            iterator = aircraft_.erase(iterator);
        } else {
            ++iterator;
        }
    }
    return previous_size - aircraft_.size();
}

void AircraftTracker::clear() noexcept {
    aircraft_.clear();
}

std::size_t AircraftTracker::size() const noexcept {
    return aircraft_.size();
}

} // namespace openadsb
