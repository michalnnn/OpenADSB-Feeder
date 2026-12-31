#pragma once

#include "openadsb/modes.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace openadsb {

enum class TrackedPositionSource {
    Airborne,
    Surface,
};

struct AircraftState {
    std::uint32_t icao_address{};
    std::optional<std::string> callsign;
    std::optional<std::int32_t> barometric_altitude_feet;
    std::optional<AirborneVelocity> airborne_velocity;
    std::optional<AirborneCprPosition> position;
    std::optional<TrackedPositionSource> position_source;
    std::vector<AirborneCprPosition> position_history;
    std::optional<double> surface_ground_speed_knots;
    bool surface_ground_speed_is_lower_bound{};
    std::optional<double> surface_ground_track_degrees;
    std::uint64_t last_seen_ms{};
    std::uint64_t valid_message_count{};
};

// Compact, bounded UI/reporting view. It deliberately omits position history.
struct AircraftSummary {
    std::uint32_t icao_address{};
    std::optional<std::string> callsign;
    std::optional<std::int32_t> barometric_altitude_feet;
    std::optional<AirborneVelocity> airborne_velocity;
    std::optional<AirborneCprPosition> position;
    std::optional<TrackedPositionSource> position_source;
    std::optional<double> surface_ground_speed_knots;
    bool surface_ground_speed_is_lower_bound{};
    std::optional<double> surface_ground_track_degrees;
    std::uint64_t last_seen_ms{};
    std::uint64_t valid_message_count{};
};

enum class TrackerUpdateStatus {
    Accepted,
    RejectedInvalid,
    RejectedOutOfOrder,
    CapacityReached,
};

// Single-owner, serialized tracker. Callers must synchronize access if sharing
// it across threads. Track count and per-aircraft position history are bounded.
class AircraftTracker {
public:
    explicit AircraftTracker(std::size_t max_aircraft = 4096, std::size_t max_position_history = 64);

    TrackerUpdateStatus ingest(const Df17Message& message);
    bool setSurfaceReferenceCoordinates(const Coordinates& reference);
    std::optional<AircraftState> find(std::uint32_t icao_address) const;
    std::vector<AircraftState> snapshot() const;
    std::vector<AircraftSummary> summarySnapshot(std::size_t max_aircraft) const;
    std::size_t expireStale(std::uint64_t now_ms, std::uint64_t timeout_ms);
    void clear() noexcept;
    std::size_t size() const noexcept;

private:
    struct TrackedAircraft {
        AircraftState state;
        std::optional<EncodedAirborneCpr> even_cpr;
        std::optional<EncodedAirborneCpr> odd_cpr;
        std::optional<EncodedSurfaceCpr> even_surface_cpr;
        std::optional<EncodedSurfaceCpr> odd_surface_cpr;
    };

    std::size_t max_aircraft_;
    std::size_t max_position_history_;
    std::optional<Coordinates> surface_reference_;
    std::unordered_map<std::uint32_t, TrackedAircraft> aircraft_;
};

} // namespace openadsb
