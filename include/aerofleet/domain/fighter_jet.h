#pragma once

#include "aerofleet/domain/airplane.h"

namespace aerofleet {

/// Combat aircraft: a specialised Airplane. Only flies patrols (no cargo, no rescue).
/// `final` forbids further inheritance and lets the compiler devirtualise calls.
class FighterJet final : public Airplane {
public:
    FighterJet(AircraftId id, std::string name, std::string manufacturer, double fuelCapacityL,
               double fuelBurnLph, double wingspanM, double maxMach, int weaponStations);

    [[nodiscard]] int weaponStations() const noexcept { return weaponStations_; }

    [[nodiscard]] std::string_view type() const noexcept override { return "FIGHTER"; }
    [[nodiscard]] bool canPerform(const Mission& mission) const override;
    [[nodiscard]] std::unique_ptr<Aircraft> clone() const override;
    [[nodiscard]] std::string describe() const override;

private:
    int weaponStations_;
};

}  // namespace aerofleet
