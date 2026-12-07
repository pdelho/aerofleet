#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <variant>

#include "aerofleet/core/position.h"

namespace aerofleet {

/// Patrol over a named area for a given time.
struct PatrolMission {
    std::string area;
    double durationH{1.0};
};

/// Carry cargo to a destination.
struct TransportMission {
    double cargoKg{0.0};
    Position destination;
};

/// Pick up people at a location (needs hover capability).
struct RescueMission {
    int persons{1};
    Position location;
};

/// [std::variant] A closed set of alternatives, stored inline (no heap, no inheritance).
/// Consume it with std::visit + utils::overloaded; the compiler checks exhaustiveness.
using Mission = std::variant<PatrolMission, TransportMission, RescueMission>;

/// "PATROL", "TRANSPORT" or "RESCUE".
[[nodiscard]] std::string_view missionName(const Mission& mission);

/// One-line description for logs / API responses.
[[nodiscard]] std::string describe(const Mission& mission);

/// [std::optional] Where the mission has to go. A patrol has no single target -> nullopt.
[[nodiscard]] std::optional<Position> targetOf(const Mission& mission);

}  // namespace aerofleet
