#pragma once

#include <spdlog/spdlog.h>

#include "aerofleet/config/config.h"

/// Thin wrapper around spdlog so that the rest of the code base never configures sinks itself.
///
/// Keys read from the properties file:
///   log.level             trace | debug | info | warn | error | critical | off   (default info)
///   log.pattern           spdlog pattern                                          (default below)
///   log.console.enabled   true/false                                              (default true)
///   log.file.enabled      true/false                                              (default false)
///   log.file.path         path of the rotating log file                           (default logs/aerofleet.log)
///   log.file.max_size_mb  size of each file before rotating                       (default 5)
///   log.file.max_files    number of rotated files to keep                         (default 3)
namespace aerofleet::logging {

inline constexpr const char* kLoggerName = "aerofleet";

/// (Re)configures the global logger from `config`. Call it once, early in main().
void init(const Config& config);

/// The project logger: `logging::get().info("x = {}", x);`
/// Works even before init() (falls back to a plain console logger).
[[nodiscard]] spdlog::logger& get();

/// Flushes and releases every logger (call at program exit).
void shutdown();

}  // namespace aerofleet::logging
