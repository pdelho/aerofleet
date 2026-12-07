#include "aerofleet/domain/aircraft.h"

#include <algorithm>
#include <utility>

#include <spdlog/fmt/fmt.h>

#include "aerofleet/logging/logging.h"

namespace aerofleet {

Aircraft::Aircraft(AircraftId id, std::string name, std::string manufacturer, double fuelCapacityL,
                   double fuelBurnLph)
    : id_{std::move(id)},  // [std::move] steal the buffers of the by-value parameters
      name_{std::move(name)},
      manufacturer_{std::move(manufacturer)},
      fuelCapacityL_{fuelCapacityL},
      fuelBurnLph_{fuelBurnLph},
      fuelL_{fuelCapacityL} {}  // new aircraft start with a full tank

double Aircraft::fuelRatio() const noexcept {
    return fuelCapacityL_ > 0.0 ? fuelL_ / fuelCapacityL_ : 0.0;
}

double Aircraft::rangeKm() const noexcept {
    if (fuelBurnLph_ <= 0.0) {
        return 0.0;
    }
    const double enduranceH = fuelL_ / fuelBurnLph_;
    // Calling a virtual function from a NON-virtual member is fine here (the object is
    // fully constructed). Doing it inside a constructor would NOT dispatch to the subclass!
    return enduranceH * 0.8 * maxSpeedKmh();
}

Aircraft& Aircraft::setCallsign(std::string callsign) {
    // [this->] `this` is an `Aircraft*` (a `const Aircraft*` inside const methods).
    // The explicit `this->` is optional but handy to make member access obvious.
    this->callsign_ = std::move(callsign);
    return *this;  // dereference the pointer to return a reference to ourselves
}

Aircraft& Aircraft::setPosition(const Position& position) {
    this->position_ = position;
    return *this;
}

Aircraft& Aircraft::setStatus(Status status) noexcept {
    this->status_ = status;
    return *this;
}

Aircraft& Aircraft::setFuel(double liters) {
    this->fuelL_ = std::clamp(liters, 0.0, fuelCapacityL_);  // std::clamp (C++17)
    return *this;
}

double Aircraft::refuel(double liters) {
    if (liters <= 0.0) {
        return 0.0;
    }
    const double free = fuelCapacityL_ - fuelL_;
    const double added = std::min(liters, free);
    fuelL_ += added;
    logging::get().debug("{} refuelled +{:.0f} L (now {:.0f}/{:.0f} L)", id_, added, fuelL_,
                         fuelCapacityL_);
    return added;
}

bool Aircraft::assignMission(Mission mission) {
    if (status_ != Status::Ready || !canPerform(mission)) {
        return false;
    }
    mission_ = std::move(mission);
    status_ = Status::InFlight;
    logging::get().info("{} accepted mission: {}", id_, aerofleet::describe(*mission_));
    return true;
}

void Aircraft::completeMission() noexcept {
    mission_.reset();
    status_ = Status::Ready;
}

std::string Aircraft::describe() const {
    std::string text = fmt::format("[{}] {} - {} ({}) status={} fuel={:.0f}/{:.0f} L range={:.0f} km",
                                   type(), id_, name_, manufacturer_, toString(status_), fuelL_,
                                   fuelCapacityL_, rangeKm());
    if (callsign_) {
        text += fmt::format(" callsign={}", *callsign_);
    }
    return text;
}

}  // namespace aerofleet
