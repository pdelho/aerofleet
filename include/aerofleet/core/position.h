#pragma once

namespace aerofleet {

/// Mean Earth radius in km (inline constexpr variable, C++17).
inline constexpr double kEarthRadiusKm = 6371.0088;

/// Geographic position.
///
/// [alignas] The struct is forced to a 32 byte boundary (e.g. to be friendly to AVX loads).
/// Since C++17, `new` / std::make_unique / std::vector honour over-aligned types
/// (aligned `operator new`). sizeof is padded up to a multiple of the alignment, and always a power of 2.
struct alignas(32) Position {
    double latitudeDeg{0.0};
    double longitudeDeg{0.0};
    double altitudeM{0.0};
};

static_assert(alignof(Position) == 32, "Position must be 32-byte aligned");
// This should always ne true, C++ always adds padding
static_assert(sizeof(Position) % alignof(Position) == 0, "size must be a multiple of alignment");

/// Great-circle (haversine) distance in km. Altitude is ignored.
/// [const&] Both parameters are read-only and cheap to bind: no copies are made.
[[nodiscard]] double distanceKm(const Position& from, const Position& to) noexcept;

/// True when latitude is in [-90, 90] and longitude in [-180, 180].
[[nodiscard]] bool isValid(const Position& position) noexcept;

}  // namespace aerofleet
