#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace aerofleet::utils {

/// Reads a whole text file. `std::nullopt` if it cannot be opened.
/// The path is taken by const& (no copy); the result is returned by value (moved/elided).
[[nodiscard]] std::optional<std::string> readFile(const std::filesystem::path& path);

}  // namespace aerofleet::utils
