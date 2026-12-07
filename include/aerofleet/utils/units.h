#pragma once

namespace aerofleet::units {

/// `inline constexpr` variables (C++17): one definition shared across all TUs.
inline constexpr double kPi = 3.14159265358979323846;
inline constexpr double kSpeedOfSoundKmh = 1225.0;  ///< Mach 1 at sea level (approx.)

/// constexpr functions can be evaluated at compile time (see static_assert below).
[[nodiscard]] constexpr double degToRad(double degrees) noexcept { return degrees * kPi / 180.0; }
[[nodiscard]] constexpr double machToKmh(double mach) noexcept { return mach * kSpeedOfSoundKmh; }

static_assert(machToKmh(1.0) == kSpeedOfSoundKmh, "Mach 1 must equal the speed of sound");

}  // namespace aerofleet::units
