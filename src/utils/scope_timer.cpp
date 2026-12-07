#include "aerofleet/utils/scope_timer.h"

#include <utility>

#include "aerofleet/logging/logging.h"

namespace aerofleet::utils {

ScopeTimer::ScopeTimer(std::string label)
    : label_{std::move(label)}, start_{std::chrono::steady_clock::now()} {}

ScopeTimer::~ScopeTimer() {
    using Millis = std::chrono::duration<double, std::milli>;
    const Millis elapsed = std::chrono::steady_clock::now() - start_;
    logging::get().debug("{} took {:.2f} ms", label_, elapsed.count());
}

}  // namespace aerofleet::utils
