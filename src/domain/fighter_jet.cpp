#include "aerofleet/domain/fighter_jet.h"

#include <spdlog/fmt/fmt.h>

namespace aerofleet {

FighterJet::FighterJet(AircraftId id, std::string name, std::string manufacturer,
                       double fuelCapacityL, double fuelBurnLph, double wingspanM, double maxMach,
                       int weaponStations)
    : Airplane{std::move(id), std::move(name),    std::move(manufacturer), fuelCapacityL,
               fuelBurnLph,   wingspanM,          maxMach,                 /*payloadKg=*/0.0},
      weaponStations_{weaponStations} {}

bool FighterJet::canPerform(const Mission& mission) const {
    return std::holds_alternative<PatrolMission>(mission);  // only patrols
}

std::unique_ptr<Aircraft> FighterJet::clone() const {
    return std::make_unique<FighterJet>(*this);
}

std::string FighterJet::describe() const {
    return Airplane::describe() + fmt::format(" | weaponStations={}", weaponStations_);
}

}  // namespace aerofleet
