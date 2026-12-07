#pragma once

#include "aerofleet/domain/aircraft.h"

namespace aerofleet {

/// Rotary-wing aircraft. Can hover, so it can do rescues; limited by payload.
class Helicopter final : public Aircraft {
public:
    /// Average weight (kg) used to turn "persons" into payload.
    static constexpr double kAveragePersonKg = 90.0;  // `static constexpr` member: no out-of-class definition needed in C++17

    Helicopter(AircraftId id, std::string name, std::string manufacturer, double fuelCapacityL,
               double fuelBurnLph, double rotorDiameterM, double maxSpeedKmh, double payloadKg,
               bool navalCapable);

    [[nodiscard]] double rotorDiameterM() const noexcept { return rotorDiameterM_; }
    [[nodiscard]] double payloadKg() const noexcept { return payloadKg_; }
    [[nodiscard]] bool navalCapable() const noexcept { return navalCapable_; }

    [[nodiscard]] std::string_view type() const noexcept override { return "HELICOPTER"; }
    [[nodiscard]] double maxSpeedKmh() const noexcept override { return maxSpeedKmh_; }
    [[nodiscard]] bool canPerform(const Mission& mission) const override;
    [[nodiscard]] std::unique_ptr<Aircraft> clone() const override;
    [[nodiscard]] std::string describe() const override;

private:
    double rotorDiameterM_;
    double maxSpeedKmh_;
    double payloadKg_;
    bool navalCapable_;
};

}  // namespace aerofleet
