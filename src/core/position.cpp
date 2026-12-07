#include "aerofleet/core/position.h"

#include <algorithm>
#include <cmath>

#include "aerofleet/utils/units.h"

namespace aerofleet {

double distanceKm(const Position& from, const Position& to) noexcept {
    using units::degToRad;
    const double lat1 = degToRad(from.latitudeDeg);
    const double lat2 = degToRad(to.latitudeDeg);
    const double dLat = lat2 - lat1;
    const double dLon = degToRad(to.longitudeDeg - from.longitudeDeg);

    const double sinLat = std::sin(dLat / 2.0);
    const double sinLon = std::sin(dLon / 2.0);
    const double h = sinLat * sinLat + std::cos(lat1) * std::cos(lat2) * sinLon * sinLon;
    return 2.0 * kEarthRadiusKm * std::asin(std::min(1.0, std::sqrt(h)));
}

bool isValid(const Position& position) noexcept {
    return position.latitudeDeg >= -90.0 && position.latitudeDeg <= 90.0 &&
           position.longitudeDeg >= -180.0 && position.longitudeDeg <= 180.0;
}

}  // namespace aerofleet
