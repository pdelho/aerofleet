#include "aerofleet/domain/fleet.h"

#include <limits>
#include <stdexcept>
#include <utility>

#include <spdlog/fmt/fmt.h>

#include "aerofleet/domain/helicopter.h"
#include "aerofleet/logging/logging.h"

namespace aerofleet {

Aircraft& Fleet::add(std::unique_ptr<Aircraft> aircraft) {
    if (!aircraft) {
        throw std::invalid_argument("Fleet::add: null aircraft");
    }
    const AircraftId id = aircraft->id();  // copy first: `aircraft` is moved below
    auto [it, inserted] = aircraft_.try_emplace(id, std::move(aircraft));
    if (!inserted) {
        throw std::invalid_argument(fmt::format("Fleet::add: duplicate aircraft id '{}'", id));
    }
    logging::get().debug("Fleet: added {} ({})", it->first, it->second->type());
    return *it->second;
}

const Aircraft* Fleet::find(std::string_view id) const noexcept {
    const auto it = aircraft_.find(id);
    return it != aircraft_.end() ? it->second.get() : nullptr;
}

Aircraft* Fleet::find(std::string_view id) noexcept {
    const auto it = aircraft_.find(id);
    return it != aircraft_.end() ? it->second.get() : nullptr;
}

Aircraft& Fleet::at(std::string_view id) {
    if (Aircraft* found = find(id)) {  // pointer -> reference conversion happens here
        return *found;
    }
    throw std::out_of_range(fmt::format("Unknown aircraft id '{}'", id));
}

const Aircraft& Fleet::at(std::string_view id) const {
    if (const Aircraft* found = find(id)) {
        return *found;
    }
    throw std::out_of_range(fmt::format("Unknown aircraft id '{}'", id));
}

const Aircraft* Fleet::nearestTo(const Position& position) const noexcept {
    const Aircraft* best = nullptr;
    double bestDistance = std::numeric_limits<double>::max();
    for (const auto& entry : aircraft_) {
        const double d = distanceKm(entry.second->position(), position);
        if (d < bestDistance) {
            bestDistance = d;
            best = entry.second.get();
        }
    }
    return best;
}

FleetStats Fleet::stats() const {
    FleetStats stats;
    stats.total = aircraft_.size();

    double fuelRatioSum = 0.0;
    double bestSpeed = -1.0;
    for (const auto& entry : aircraft_) {
        const Aircraft& aircraft = *entry.second;
        // dynamic_cast on a pointer: nullptr if the dynamic type does not match.
        if (dynamic_cast<const Helicopter*>(&aircraft) != nullptr) {
            ++stats.helicopters;
        } else {
            ++stats.airplanes;  // Airplane and FighterJet
        }
        fuelRatioSum += aircraft.fuelRatio();
        if (aircraft.maxSpeedKmh() > bestSpeed) {
            bestSpeed = aircraft.maxSpeedKmh();
            stats.fastest = aircraft.id();
        }
    }
    if (stats.total > 0) {
        stats.averageFuelRatio = fuelRatioSum / static_cast<double>(stats.total);
    }
    return stats;
}

}  // namespace aerofleet
