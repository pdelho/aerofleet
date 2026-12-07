#pragma once

#include "aerofleet/domain/aircraft.h"

namespace aerofleet {

/// Fixed-wing aircraft (transport, tanker...). Cannot hover, so it cannot do rescues.
class Airplane : public Aircraft {
public:
    Airplane(AircraftId id, std::string name, std::string manufacturer, double fuelCapacityL,
             double fuelBurnLph, double wingspanM, double maxMach, double payloadKg);

    [[nodiscard]] double wingspanM() const noexcept { return wingspanM_; }
    [[nodiscard]] double maxMach() const noexcept { return maxMach_; }
    [[nodiscard]] double payloadKg() const noexcept { return payloadKg_; }

    // `override` makes the compiler verify that we really override a virtual function.
    [[nodiscard]] std::string_view type() const noexcept override { return "AIRPLANE"; }
    [[nodiscard]] double maxSpeedKmh() const noexcept override;
    [[nodiscard]] bool canPerform(const Mission& mission) const override;
    [[nodiscard]] std::unique_ptr<Aircraft> clone() const override;
    [[nodiscard]] std::string describe() const override;

private:
    double wingspanM_;
    double maxMach_;
    double payloadKg_;
};

}  // namespace aerofleet
