#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <utility>

#include "aerofleet/domain/fighter_jet.h"
#include "aerofleet/domain/helicopter.h"

namespace testing_helpers {

/// Path of a fixture inside tests/data (compile definition set in tests/CMakeLists.txt).
inline std::filesystem::path fixture(const std::string& fileName) {
    return std::filesystem::path{AEROFLEET_TEST_DATA_DIR} / fileName;
}

/// Heavy transport: 30 t payload, ~5700 km range with full tanks.
inline std::unique_ptr<aerofleet::Airplane> makeTransport(std::string id,
                                                          const aerofleet::Position& where = {}) {
    auto plane = std::make_unique<aerofleet::Airplane>(std::move(id), "Test Transport", "TestCorp",
                                                       50000.0, 6000.0, 40.0, 0.7, 30000.0);
    plane->setPosition(where);
    return plane;
}

/// Fighter: Mach 2, no payload.
inline std::unique_ptr<aerofleet::FighterJet> makeFighter(std::string id,
                                                          const aerofleet::Position& where = {}) {
    auto jet = std::make_unique<aerofleet::FighterJet>(std::move(id), "Test Fighter", "TestCorp", 6000.0,
                                                       3500.0, 11.0, 2.0, 12);
    jet->setPosition(where);
    return jet;
}

/// Helicopter: 2 t payload, ~830 km range with full tanks.
inline std::unique_ptr<aerofleet::Helicopter> makeHelicopter(std::string id,
                                                             const aerofleet::Position& where = {}) {
    auto heli = std::make_unique<aerofleet::Helicopter>(std::move(id), "Test Heli", "TestCorp", 1000.0,
                                                        250.0, 12.0, 260.0, 2000.0, false);
    heli->setPosition(where);
    return heli;
}

inline const aerofleet::Position kMadrid{40.4168, -3.7038, 650.0};
inline const aerofleet::Position kParis{48.8566, 2.3522, 35.0};
inline const aerofleet::Position kZaragoza{41.6488, -0.8891, 200.0};

}  // namespace testing_helpers
