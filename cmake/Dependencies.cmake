# Third-party dependencies, fetched at configure time (needs network + git).
include(FetchContent)

# --- spdlog: fast logging (uses its bundled fmt) ---------------------------
FetchContent_Declare(spdlog
  GIT_REPOSITORY https://github.com/gabime/spdlog.git
  GIT_TAG        v1.14.1
  GIT_SHALLOW    TRUE)

# --- cpp-httplib: tiny header-only HTTP server/client ----------------------
# Keep it free of optional system libs so builds are reproducible.
set(HTTPLIB_USE_OPENSSL_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_ZLIB_IF_AVAILABLE    OFF CACHE BOOL "" FORCE)
set(HTTPLIB_USE_BROTLI_IF_AVAILABLE  OFF CACHE BOOL "" FORCE)
FetchContent_Declare(httplib
  GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
  GIT_TAG        v0.15.3
  GIT_SHALLOW    TRUE)

FetchContent_MakeAvailable(spdlog httplib)

# --- GoogleTest ------------------------------------------------------------
if(AEROFLEET_BUILD_TESTS)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)   # MSVC runtime consistency
  FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
    GIT_SHALLOW    TRUE)
  FetchContent_MakeAvailable(googletest)
endif()
