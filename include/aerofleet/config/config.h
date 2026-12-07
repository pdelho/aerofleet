#pragma once

#include <cstddef>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace aerofleet {

/// Reader of `key=value` properties files.
///
/// Format: one `key=value` per line; blank lines and lines starting with `#` or `;` are ignored;
/// keys and values are trimmed; only the FIRST '=' splits (values may contain '=').
///
/// Environment overrides (12-factor / Docker friendly): for key `log.level` the variable
/// `AEROFLEET_LOG_LEVEL` wins over the file (dots -> underscores, upper case).
class Config {
public:
    /// Throws ConfigError if the file cannot be read or a line is malformed.
    [[nodiscard]] static Config fromFile(const std::filesystem::path& path);
    [[nodiscard]] static Config fromString(std::string_view content);

    /// `std::nullopt` when the key is not defined (neither in env nor in the file).
    [[nodiscard]] std::optional<std::string> get(std::string_view key) const;

    [[nodiscard]] std::string getString(std::string_view key, std::string_view defaultValue) const;
    [[nodiscard]] int getInt(std::string_view key, int defaultValue) const;
    [[nodiscard]] double getDouble(std::string_view key, double defaultValue) const;
    /// Accepts true/false, yes/no, on/off, 1/0 (case-insensitive).
    [[nodiscard]] bool getBool(std::string_view key, bool defaultValue) const;

    [[nodiscard]] std::size_t size() const noexcept { return values_.size(); }

private:
    // the less is a comparator, allows direct search by string_value wo copying string
    std::map<std::string, std::string, std::less<>> values_;
};

}  // namespace aerofleet
