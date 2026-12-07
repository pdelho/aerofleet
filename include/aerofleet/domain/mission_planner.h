#pragma once

#include <optional>
#include <vector>

#include "aerofleet/domain/fleet.h"
#include "aerofleet/domain/mission.h"

namespace aerofleet {

/// Chooses the best aircraft for a mission and assigns it.
///
/// [reference member] The planner stores a `Fleet&`: it does NOT own the fleet, so the fleet
/// must outlive the planner. A reference member can't be reseated, which makes the class
/// non-assignable (a good thing here).
class MissionPlanner {
public:
    struct Assignment {
        AircraftId aircraftId;
        Mission mission;
        double distanceToTargetKm{0.0};
    };

    // Fleet handles the aircrafts, not missionplaner -> not sinking
    explicit MissionPlanner(Fleet& fleet) noexcept : fleet_{fleet} {}

    /// READY aircraft that can perform the mission and have range for the round trip.
    /// Returns non-owning pointers into the fleet.
    [[nodiscard]] std::vector<const Aircraft*> candidatesFor(const Mission& mission) const;

    /// Picks the closest candidate (ties: fastest aircraft), assigns the mission to it.
    /// `std::nullopt` when nobody is suitable.
    [[nodiscard]] std::optional<Assignment> assign(const Mission& mission);

private:
    Fleet& fleet_;
};

}  // namespace aerofleet
