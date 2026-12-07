# Core library: everything except main(). Linked by the app AND by the tests.
# Explicit source list (no file(GLOB)) so CMake re-configures when files are added.
add_library(aerofleet_core STATIC
  core/types.cpp
  core/position.cpp
  utils/string_utils.cpp
  utils/file_utils.cpp
  utils/scope_timer.cpp
  config/config.cpp
  logging/logging.cpp
  domain/mission.cpp
  domain/aircraft.cpp
  domain/airplane.cpp
  domain/fighter_jet.cpp
  domain/helicopter.cpp
  domain/fleet.cpp
  domain/mission_planner.cpp
  io/csv_reader.cpp
  io/fleet_loader.cpp
  net/json.cpp
  net/fleet_server.cpp
  examples/pointers_and_references.cpp)

add_library(aerofleet::core ALIAS aerofleet_core)

# Public headers live in include/aerofleet/... and are included as <aerofleet/...> or "aerofleet/...".
target_include_directories(aerofleet_core PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>)

target_link_libraries(aerofleet_core
  PUBLIC  spdlog::spdlog          # logging.h exposes spdlog types
  PRIVATE httplib::httplib        # only used in fleet_server.cpp (pimpl)
          aerofleet_warnings)
