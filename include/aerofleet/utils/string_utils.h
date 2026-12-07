#pragma once

#include <cerrno>
#include <charconv>
#include <cstdlib>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <vector>

/// @file string_utils.h
/// Small, allocation-friendly text helpers built on std::string_view.
namespace aerofleet::utils {

/// Removes leading/trailing whitespace. Returns a view INTO `text` (no copy).
[[nodiscard]] std::string_view trim(std::string_view text) noexcept;

/// Splits on `delimiter`. Empty pieces are kept ("a,,b" -> {"a","","b"}).
/// The returned views point into `text`, which must outlive them.
[[nodiscard]] std::vector<std::string_view> split(std::string_view text, char delimiter);

[[nodiscard]] std::string toLower(std::string_view text);
[[nodiscard]] std::string toUpper(std::string_view text);
[[nodiscard]] bool iequals(std::string_view a, std::string_view b);

/// Joins any number of streamable values with a separator: joinWith(", ", "a", 1, 2.5) -> "a, 1, 2.5".
///
/// Shows a C++17 FOLD EXPRESSION: `( expr , ... )` expands the parameter pack over the comma operator.
template <typename... Args>
[[nodiscard]] std::string joinWith([[maybe_unused]] std::string_view separator, const Args&... args) {
    std::ostringstream out;
    [[maybe_unused]] bool first = true;  // both unused when the pack is empty
    ((out << (first ? std::string{} : std::string{separator}) << args, first = false), ...);
    return out.str();
}

/// Parses a whole string as a number, `std::nullopt` on any error / trailing garbage.
///
/// Shows `if constexpr` (C++17): the branch that does not match T is discarded at
/// compile time, so each instantiation only contains code that is valid for it.
template <typename T>
[[nodiscard]] std::optional<T> parseNumber(std::string_view text) {
    static_assert(std::is_arithmetic_v<T> && !std::is_same_v<T, bool>,
                  "parseNumber supports integral and floating point types (not bool)");
    text = trim(text);
    if (text.empty()) {
        return std::nullopt;
    }

    if constexpr (std::is_integral_v<T>) {
        T value{};
        const char* first = text.data();
        const char* last = text.data() + text.size();
        const auto [ptr, ec] = std::from_chars(first, last, value);  // structured bindings
        if (ec != std::errc{} || ptr != last) {
            return std::nullopt;
        }
        return value;
    } else {
        // std::from_chars for floating point is not available in every standard
        // library yet (older libc++), so strtod is the portable choice here.
        const std::string copy{text};  // strtod needs a NUL-terminated string
        char* end = nullptr;
        errno = 0;
        const double value = std::strtod(copy.c_str(), &end);
        if (end != copy.c_str() + copy.size() || errno == ERANGE) {
            return std::nullopt;
        }
        return static_cast<T>(value);
    }
}

}  // namespace aerofleet::utils
