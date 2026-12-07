cmake_minimum_required(VERSION 3.21)

project(aerofleet
        VERSION 1.0.0
        DESCRIPTION "Fleet management demo to practise modern C++17"
        LANGUAGES CXX)

# ---------------------------------------------------------------------------
# Language standard
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)               # -std=c++17 instead of -std=gnu++17
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)       # used by CLion / clang-tidy

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
option(AEROFLEET_BUILD_TESTS         "Build the unit/integration tests"     ON)
option(AEROFLEET_WARNINGS_AS_ERRORS  "Treat compiler warnings as errors"    OFF)
option(AEROFLEET_ENABLE_SANITIZERS   "Enable ASan + UBSan (GCC/Clang only)" OFF)

# Executables end up in the build root so that the copied config/ and data/
# folders sit right next to them (CLion runs the app from that folder).
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

list(APPEND CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)
include(CompilerWarnings)
include(Sanitizers)
include(Dependencies)

# ---------------------------------------------------------------------------
# Targets
# ---------------------------------------------------------------------------
add_subdirectory(src)      # library  : aerofleet_core
add_subdirectory(apps)     # program  : aerofleet_app

if(AEROFLEET_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)  # program  : aerofleet_tests  (+ custom target run_tests)
endif()

# ---------------------------------------------------------------------------
# Optional API docs: cmake --build <dir> --target docs
# ---------------------------------------------------------------------------
find_package(Doxygen QUIET)
if(DOXYGEN_FOUND)
  configure_file(${PROJECT_SOURCE_DIR}/docs/Doxyfile.in ${CMAKE_BINARY_DIR}/Doxyfile @ONLY)
  add_custom_target(docs
    COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_BINARY_DIR}/Doxyfile
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    COMMENT "Generating API documentation with Doxygen"
    VERBATIM)
endif()

# ---------------------------------------------------------------------------
# Install
# ---------------------------------------------------------------------------
install(TARGETS aerofleet_app RUNTIME DESTINATION bin)
install(DIRECTORY config data DESTINATION share/aerofleet)
