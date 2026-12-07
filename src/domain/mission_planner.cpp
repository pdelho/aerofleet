#include "aerofleet/domain/mission_planner.h"

#include <cmath>
#include <limits>

#include "aerofleet/logging/logging.h"

namespace aerofleet {

namespace {

/// Distance to the mission target (0 if the mission has none, e.g. a patrol).
double distanceToTarget(const Aircraft& aircraft, const Mission& mission) {
    if (const auto target = targetOf(mission)) {  // if-with-initializer (C++17)
        return distanceKm(aircraft.position(), *target);
    }
    return 0.0;
}

bool isSuitable(const Aircraft& aircraft, const Mission& mission) {
    if (aircraft.status() != Status::Ready || !aircraft.canPerform(mission)) {
        return false;
    }
    // Round trip must fit in the current range (patrols have distance 0 -> always fit).
    return 2.0 * distanceToTarget(aircraft, mission) <= aircraft.rangeKm();
}

}  // namespace

std::vector<const Aircraft*> MissionPlanner::candidatesFor(const Mission& mission) const {
    const Fleet& constFleet = fleet_;  // read-only view of the fleet
    return constFleet.filter([&mission](const Aircraft& a) { return isSuitable(a, mission); });
}

std::optional<MissionPlanner::Assignment> MissionPlanner::assign(const Mission& mission) {
    Aircraft* best = nullptr;
    double bestDistance = std::numeric_limits<double>::max();

    // Explicit alternative: [mission, &best, &bestDistance, this] (include `this` to access `fleet_`).
    fleet_.forEach([&](Aircraft& aircraft) {  // non-const overload -> Aircraft&
        if (!isSuitable(aircraft, mission)) {
            return;
        }
        const double d = distanceToTarget(aircraft, mission);
        const bool closer = d < bestDistance - 1e-9;
        const bool sameDistanceButFaster =
            std::abs(d - bestDistance) <= 1e-9 && best != nullptr && aircraft.maxSpeedKmh() > best->maxSpeedKmh();
        if (best == nullptr || closer || sameDistanceButFaster) {
            best = &aircraft;  // address-of: raw non-owning pointer to the winner
            bestDistance = d;
        }
    });

    if (best == nullptr) {
        logging::get().warn("No suitable aircraft for mission: {}", describe(mission));
        return std::nullopt;
    }
    if (!best->assignMission(mission)) {  // [[nodiscard]] result is checked
        return std::nullopt;
    }
    return Assignment{best->id(), mission, bestDistance};
}

}  // namespace aerofleet
