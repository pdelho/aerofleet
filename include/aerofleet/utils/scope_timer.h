#pragma once

#include <chrono>
#include <string>

namespace aerofleet::utils {

/// RAII stopwatch: logs (debug level) how long the enclosing scope took.
///
///     { ScopeTimer timer{"loadFleet"}; ...work...; }   // logs "loadFleet took 3.2 ms"
///
/// RAII = acquire in the constructor, release in the destructor: runs even when exceptions fly.
class ScopeTimer {
public:
    explicit ScopeTimer(std::string label);
    ~ScopeTimer();

    // A timer must not be copied or moved: it would log twice.
    ScopeTimer(const ScopeTimer&) = delete;
    ScopeTimer& operator=(const ScopeTimer&) = delete;

private:
    std::string label_;
    std::chrono::steady_clock::time_point start_;
};

}  // namespace aerofleet::utils
