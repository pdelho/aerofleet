#include "aerofleet/domain/helicopter.h"

#include <spdlog/fmt/fmt.h>

#include "aerofleet/utils/overloaded.h"

namespace aerofleet {

Helicopter::Helicopter(AircraftId id, std::string name, std::string manufacturer,
                       double fuelCapacityL, double fuelBurnLph, double rotorDiameterM,
                       double maxSpeedKmh, double payloadKg, bool navalCapable)
    : Aircraft{std::move(id), std::move(name), std::move(manufacturer), fuelCapacityL, fuelBurnLph},
      rotorDiameterM_{rotorDiameterM},
      maxSpeedKmh_{maxSpeedKmh},
      payloadKg_{payloadKg},
      navalCapable_{navalCapable} {}

bool Helicopter::canPerform(const Mission& mission) const {
    using utils::overloaded;
    return std::visit(
        overloaded{[](const PatrolMission&) { return true; },
                   [this](const TransportMission& m) { return m.cargoKg <= payloadKg_; },
                   [this](const RescueMission& m) {
                       return static_cast<double>(m.persons) * kAveragePersonKg <= payloadKg_;
                   }},
        mission);
}

std::unique_ptr<Aircraft> Helicopter::clone() const {
    return std::make_unique<Helicopter>(*this);
}

std::string Helicopter::describe() const {
    return Aircraft::describe() + fmt::format(" | rotor={:.1f} m payload={:.0f} kg naval={}",
                                              rotorDiameterM_, payloadKg_, navalCapable_);
}

}  // namespace aerofleet
