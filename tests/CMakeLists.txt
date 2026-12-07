include(GoogleTest)

add_executable(aerofleet_tests
  test_string_utils.cpp
  test_position.cpp
  test_mission.cpp
  test_aircraft.cpp
  test_fleet.cpp
  test_mission_planner.cpp
  test_config.cpp
  test_logging.cpp
  test_csv_reader.cpp
  test_fleet_loader.cpp
  test_json.cpp
  test_fleet_server.cpp)

target_link_libraries(aerofleet_tests PRIVATE
  aerofleet::core
  GTest::gtest_main
  httplib::httplib          # the server test uses the httplib *client*
  aerofleet_warnings)

# Fixtures are read straight from the source tree: tests don't depend on the working directory.
target_compile_definitions(aerofleet_tests PRIVATE
  AEROFLEET_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")

# Registers every TEST(...) as an individual CTest entry (shows up one by one in CLion).
gtest_discover_tests(aerofleet_tests DISCOVERY_MODE PRE_TEST)

# "Artifact" to run the tests:   cmake --build <dir> --target run_tests
add_custom_target(run_tests
  COMMAND ${CMAKE_CTEST_COMMAND} -C $<CONFIG> --output-on-failure
  WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
  DEPENDS aerofleet_tests
  COMMENT "Running unit and integration tests"
  VERBATIM)
