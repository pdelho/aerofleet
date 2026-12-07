#pragma once

#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include "aerofleet/core/position.h"
#include "aerofleet/core/types.h"
#include "aerofleet/domain/mission.h"

namespace aerofleet {

/// Abstract base class of every flying platform.
///
/// OOP concepts shown here:
///  - abstract interface (pure virtual functions) + a virtual destructor
///  - "virtual copy constructor" idiom: clone() returns a std::unique_ptr
///  - non-virtual interface: public non-virtual helpers (rangeKm) built on virtual hooks
///  - copy is disabled publicly (object slicing!) but available to subclasses (protected)
///  - fluent setters returning `*this` by reference
class Aircraft {
public:
    Aircraft(AircraftId id, std::string name, std::string manufacturer, double fuelCapacityL,
             double fuelBurnLph);

    /// [virtual destructor] Mandatory: we delete derived objects through Aircraft*/unique_ptr<Aircraft>.
    virtual ~Aircraft() = default;

    Aircraft& operator=(const Aircraft&) = delete;

    // ---- read-only accessors -------------------------------------------------
    // [const&] return a const reference to the member: no copy, caller can't modify it.
    // [nodiscard] ignoring the return value of a pure getter is always a bug.
    [[nodiscard]] const AircraftId& id() const noexcept { return id_; }
    [[nodiscard]] const std::string& name() const noexcept { return name_; }
    [[nodiscard]] const std::string& manufacturer() const noexcept { return manufacturer_; }
    [[nodiscard]] Status status() const noexcept { return status_; }
    [[nodiscard]] const Position& position() const noexcept { return position_; }
    [[nodiscard]] double fuelL() const noexcept { return fuelL_; }
    [[nodiscard]] double fuelCapacityL() const noexcept { return fuelCapacityL_; }
    [[nodiscard]] double fuelBurnLph() const noexcept { return fuelBurnLph_; }
    [[nodiscard]] const std::optional<std::string>& callsign() const noexcept { return callsign_; }
    [[nodiscard]] const std::optional<Mission>& mission() const noexcept { return mission_; }

    /// Fuel as a ratio in [0, 1].
    [[nodiscard]] double fuelRatio() const noexcept;

    /// Estimated range in km at 80 % of max speed with the current fuel.
    [[nodiscard]] double rangeKm() const noexcept;

    // ---- fluent setters ------------------------------------------------------
    // [&] They return `Aircraft&` (a reference to *this) so calls can be chained:
    //     aircraft.setCallsign("X").setStatus(Status::Ready).setPosition(p);
    Aircraft& setCallsign(std::string callsign);
    Aircraft& setPosition(const Position& position);
    Aircraft& setStatus(Status status) noexcept;
    Aircraft& setFuel(double liters);  ///< clamped to [0, capacity]

    // ---- behaviour -----------------------------------------------------------
    /// Adds fuel and returns the liters ACTUALLY added (tank may be nearly full).
    /// [nodiscard] on purpose: the caller usually wants to know how much was added.
    [[nodiscard]] double refuel(double liters);

    /// Accepts the mission only if READY and the platform can perform it.
    /// [by value + std::move] The parameter is copied only if the caller passes an lvalue;
    /// rvalues are moved all the way into the member.
    [[nodiscard]] bool assignMission(Mission mission);

    /// Clears the mission and goes back to READY.
    void completeMission() noexcept;

    // ---- polymorphic interface -------------------------------------------------
    [[nodiscard]] virtual std::string_view type() const noexcept = 0;
    [[nodiscard]] virtual double maxSpeedKmh() const noexcept = 0;
    [[nodiscard]] virtual bool canPerform(const Mission& mission) const = 0;
    [[nodiscard]] virtual std::unique_ptr<Aircraft> clone() const = 0;

    /// Default textual description; subclasses extend it by calling Aircraft::describe().
    [[nodiscard]] virtual std::string describe() const;

protected:
    /// Only derived classes may copy (used by clone()). Prevents slicing from outside.
    Aircraft(const Aircraft&) = default;

private:
    AircraftId id_;
    std::string name_;
    std::string manufacturer_;
    double fuelCapacityL_;
    double fuelBurnLph_;
    double fuelL_;
    Status status_{Status::Ready};
    Position position_{};
    std::optional<std::string> callsign_;
    std::optional<Mission> mission_;
};

}  // namespace aerofleet
