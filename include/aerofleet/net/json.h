#pragma once

#include <string>
#include <string_view>

#include "aerofleet/domain/aircraft.h"
#include "aerofleet/domain/fleet.h"
#include "aerofleet/domain/mission_planner.h"

/// Minimal JSON serialisation for the HTTP API (write-only, no external dependency).
namespace aerofleet::net {

[[nodiscard]] std::string jsonEscape(std::string_view text);
[[nodiscard]] std::string toJson(const Aircraft& aircraft);
[[nodiscard]] std::string toJson(const FleetStats& stats);
[[nodiscard]] std::string toJson(const MissionPlanner::Assignment& assignment);

/// {"error":"message"}
[[nodiscard]] std::string errorJson(std::string_view message);

}  // namespace aerofleet::net
