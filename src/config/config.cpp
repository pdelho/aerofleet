#include "aerofleet/config/config.h"

#include <cstdlib>

#include <spdlog/fmt/fmt.h>

#include "aerofleet/core/errors.h"
#include "aerofleet/utils/file_utils.h"
#include "aerofleet/utils/string_utils.h"

namespace aerofleet {

namespace {

/// "log.level" -> "AEROFLEET_LOG_LEVEL"
std::string envNameFor(std::string_view key) {
    std::string name = "AEROFLEET_" + utils::toUpper(key);
    for (char& c : name) {
        if (c == '.' || c == '-') {
            c = '_';
        }
    }
    return name;
}

std::optional<std::string> readEnv(std::string_view key) {
    const std::string name = envNameFor(key);
    const char* value = std::getenv(name.c_str());  // may be nullptr
    if (value == nullptr || *value == '\0') {
        return std::nullopt;
    }
    return std::string{value};
}

}  // namespace

Config Config::fromFile(const std::filesystem::path& path) {
    const auto content = utils::readFile(path);
    if (!content) {
        throw ConfigError(fmt::format("Cannot read configuration file '{}'", path.string()));
    }
    return fromString(*content);
}

Config Config::fromString(std::string_view content) {
    Config config;
    std::size_t lineNumber = 0;
    for (const std::string_view rawLine : utils::split(content, '\n')) {
        ++lineNumber;
        const std::string_view line = utils::trim(rawLine);
        if (line.empty() || line.front() == '#' || line.front() == ';') {
            continue;
        }
        const auto equals = line.find('=');
        if (equals == std::string_view::npos) {
            throw ConfigError(fmt::format("Config line {}: expected 'key=value' but got '{}'",
                                          lineNumber, line));
        }
        const std::string_view key = utils::trim(line.substr(0, equals));
        const std::string_view value = utils::trim(line.substr(equals + 1));
        if (key.empty()) {
            throw ConfigError(fmt::format("Config line {}: empty key", lineNumber));
        }
        config.values_[std::string{key}] = std::string{value};
    }
    return config;
}

std::optional<std::string> Config::get(std::string_view key) const {
    if (auto fromEnv = readEnv(key)) {
        return fromEnv;
    }
    if (const auto it = values_.find(key); it != values_.end()) {
        return it->second;
    }
    return std::nullopt;
}

std::string Config::getString(std::string_view key, std::string_view defaultValue) const {
    // value_or: the std::optional API for "use this or else that".
    return get(key).value_or(std::string{defaultValue});
}

int Config::getInt(std::string_view key, int defaultValue) const {
    const auto text = get(key);
    if (!text) {
        return defaultValue;
    }
    if (const auto parsed = utils::parseNumber<int>(*text); parsed.has_value()) {
        return *parsed;
    }
    throw ConfigError(fmt::format("Config key '{}': '{}' is not a valid integer", key, *text));
}

double Config::getDouble(std::string_view key, double defaultValue) const {
    const auto text = get(key);
    if (!text) {
        return defaultValue;
    }
    if (const auto parsed = utils::parseNumber<double>(*text)) {
        return *parsed;
    }
    throw ConfigError(fmt::format("Config key '{}': '{}' is not a valid number", key, *text));
}

bool Config::getBool(std::string_view key, bool defaultValue) const {
    const auto text = get(key);
    if (!text) {
        return defaultValue;
    }
    const std::string lowered = utils::toLower(*text);
    if (lowered == "true" || lowered == "yes" || lowered == "on" || lowered == "1") {
        return true;
    }
    if (lowered == "false" || lowered == "no" || lowered == "off" || lowered == "0") {
        return false;
    }
    throw ConfigError(fmt::format("Config key '{}': '{}' is not a valid boolean", key, *text));
}

}  // namespace aerofleet
