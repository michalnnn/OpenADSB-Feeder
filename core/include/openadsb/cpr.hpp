#pragma once

#include "openadsb/station_location.hpp"

#include <cstdint>
#include <optional>

namespace openadsb {

struct EncodedAirborneCpr {
    bool odd_frame{};
    std::uint32_t latitude_cpr{};
    std::uint32_t longitude_cpr{};
    std::uint64_t received_at_ms{};
};

struct EncodedSurfaceCpr {
    bool odd_frame{};
    std::uint32_t latitude_cpr{};
    std::uint32_t longitude_cpr{};
    std::uint64_t received_at_ms{};
};

struct AirborneCprPosition {
    double latitude_degrees{};
    double longitude_degrees{};
    std::uint64_t received_at_ms{};
};
using SurfaceCprPosition = AirborneCprPosition;

// Resolves an even/odd airborne CPR pair no more than 10 seconds apart.
// Both timestamps must use the same clock domain.
std::optional<AirborneCprPosition> decodeGlobalAirborneCpr(
    const EncodedAirborneCpr& even,
    const EncodedAirborneCpr& odd) noexcept;

// Resolves a surface even/odd pair using a reference near the aircraft.
// Surface CPR has 90-degree quadrant ambiguity; the closest reference solution
// is returned. The default 10-second age limit is conservative.
std::optional<SurfaceCprPosition> decodeGlobalSurfaceCpr(
    const EncodedSurfaceCpr& even,
    const EncodedSurfaceCpr& odd,
    const Coordinates& reference,
    std::uint64_t max_pair_age_ms = 10000) noexcept;

} // namespace openadsb
