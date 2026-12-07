#pragma once

#include <filesystem>
#include <memory>
#include <vector>

#include "aerofleet/domain/fleet.h"
#include "aerofleet/domain/fighter_jet.h"
#include "aerofleet/domain/helicopter.h"

namespace aerofleet {

/// Builds airplanes from `planes.csv`.
///
/// Required columns: id,name,manufacturer,role,wingspan_m,max_mach,payload_kg,fuel_capacity_l,
///                   fuel_burn_lph,latitude,longitude,altitude_m
/// Optional columns: status,fuel_l,callsign,weapon_stations
/// `role == fighter` creates a FighterJet, any other role a plain Airplane.
///
/// [polymorphic factory] FighterJet objects are returned through `unique_ptr<Airplane>`.
[[nodiscard]] std::vector<std::unique_ptr<Airplane>> loadAirplanes(const std::filesystem::path& csvPath);

/// Builds helicopters from `helicopters.csv`.
///
/// Required columns: id,name,manufacturer,rotor_diameter_m,max_speed_kmh,payload_kg,
///                   fuel_capacity_l,fuel_burn_lph,naval,latitude,longitude,altitude_m
/// Optional columns: status,fuel_l,callsign
[[nodiscard]] std::vector<std::unique_ptr<Helicopter>> loadHelicopters(const std::filesystem::path& csvPath);

/// Loads both files CONCURRENTLY (std::async) and merges them into one Fleet.
/// Exceptions thrown by a loader thread are re-thrown here by future::get().
[[nodiscard]] Fleet loadFleet(const std::filesystem::path& planesCsv,
                              const std::filesystem::path& helicoptersCsv);

}  // namespace aerofleet
