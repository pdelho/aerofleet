#include "aerofleet/domain/airplane.h"

#include <spdlog/fmt/fmt.h>

#include "aerofleet/utils/overloaded.h"
#include "aerofleet/utils/units.h"

namespace aerofleet {

Airplane::Airplane(AircraftId id, std::string name, std::string manufacturer, double fuelCapacityL,
                   double fuelBurnLph, double wingspanM, double maxMach, double payloadKg)
    : Aircraft{std::move(id), std::move(name), std::move(manufacturer), fuelCapacityL, fuelBurnLph},
      wingspanM_{wingspanM},
      maxMach_{maxMach},
      payloadKg_{payloadKg} {}

double Airplane::maxSpeedKmh() const noexcept {
    return units::machToKmh(maxMach_);
}

bool Airplane::canPerform(const Mission& mission) const {
    using utils::overloaded;
    return std::visit(overloaded{[](const PatrolMission&) { return true; },
                                 // [this] captured: `this` is `const Airplane*` in a const method
                                 [this](const TransportMission& m) { return m.cargoKg <= payloadKg_; },
                                 [](const RescueMission&) { return false; }},
                      mission);
}

// Another way
/**
bool Airplane::canPerform(const Mission& mission) const {
    return std::visit([this](const auto& m) {
        using MissionType = std::decay_t<decltype(m)>;

        if constexpr (std::is_same_v<MissionType, PatrolMission>) {
            return true;
        } else if constexpr (std::is_same_v<MissionType, TransportMission>) {
            return m.cargoKg <= payloadKg_;
        } else if constexpr (std::is_same_v<MissionType, RescueMission>) {
            return false;
        }
    }, mission);
}
*/


std::unique_ptr<Aircraft> Airplane::clone() const {
    // [make_unique] preferred over `new`: exception safe and no naked owning pointer.
    // *this is copied through the (protected in base, implicit in derived) copy constructor.
    return std::make_unique<Airplane>(*this);
}

std::string Airplane::describe() const {
    return Aircraft::describe() +  // call the base implementation explicitly
           fmt::format(" | wingspan={:.1f} m maxMach={:.2f} payload={:.0f} kg", wingspanM_, maxMach_,
                       payloadKg_);
}

}  // namespace aerofleet
