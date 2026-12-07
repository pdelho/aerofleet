#include "aerofleet/core/types.h"

#include "aerofleet/utils/string_utils.h"

namespace aerofleet {

std::string_view toString(Status status) noexcept {
    switch (status) {
        case Status::Grounded:    return "GROUNDED";
        case Status::Ready:       return "READY";
        case Status::InFlight:    return "IN_FLIGHT";
        case Status::Maintenance: return "MAINTENANCE";
    }
    return "UNKNOWN";  // unreachable unless an invalid value was cast into the enum
}

std::optional<Status> statusFromString(std::string_view text) {
    using utils::iequals;
    if (iequals(text, "GROUNDED"))    return Status::Grounded;
    if (iequals(text, "READY"))       return Status::Ready;
    if (iequals(text, "IN_FLIGHT") || iequals(text, "INFLIGHT")) return Status::InFlight;
    if (iequals(text, "MAINTENANCE")) return Status::Maintenance;
    return std::nullopt;
}

}  // namespace aerofleet
