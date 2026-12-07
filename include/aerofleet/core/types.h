#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace aerofleet {

/// Unique identifier of an aircraft (e.g. "A400M-01").
using AircraftId = std::string;

/// Operational status. `enum class` = scoped + strongly typed (no implicit int conversion). Need static_cast<std::uint8_t>(status)
enum class Status : std::uint8_t { Grounded, Ready, InFlight, Maintenance };

/// Human readable name, e.g. "IN_FLIGHT". Returns a view of a string literal (no allocation, don't return local string).
[[nodiscard]] std::string_view toString(Status status) noexcept;

/// Case-insensitive parse ("ready", "READY", "in_flight"...). `nullopt` when unknown.
[[nodiscard]] std::optional<Status> statusFromString(std::string_view text);

}  // namespace aerofleet
