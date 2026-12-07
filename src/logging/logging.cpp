#include "aerofleet/logging/logging.h"

#include <filesystem>
#include <memory>
#include <mutex>
#include <vector>

#include <spdlog/sinks/null_sink.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>

#include "aerofleet/utils/string_utils.h"

namespace aerofleet::logging {

namespace {

std::mutex& registryMutex() {
    static std::mutex mutex;  // function-local static: thread-safe initialisation since C++11
    return mutex;
}

std::optional<spdlog::level::level_enum> parseLevel(std::string_view text) {
    // spdlog::level::from_str silently returns `off` for unknown names, so we validate ourselves.
    const std::string name = utils::toLower(text);
    if (name == "trace")                    return spdlog::level::trace;
    if (name == "debug")                    return spdlog::level::debug;
    if (name == "info")                     return spdlog::level::info;
    if (name == "warn" || name == "warning") return spdlog::level::warn;
    if (name == "error" || name == "err")   return spdlog::level::err;
    if (name == "critical")                 return spdlog::level::critical;
    if (name == "off")                      return spdlog::level::off;
    return std::nullopt;
}

}  // namespace

void init(const Config& config) {
    const std::lock_guard<std::mutex> lock{registryMutex()};

    const std::string levelText = config.getString("log.level", "info");
    const auto parsedLevel = parseLevel(levelText);
    const spdlog::level::level_enum level = parsedLevel.value_or(spdlog::level::info);

    std::vector<spdlog::sink_ptr> sinks;
    if (config.getBool("log.console.enabled", true)) {
        sinks.push_back(std::make_shared<spdlog::sinks::stdout_color_sink_mt>());
    }
    if (config.getBool("log.file.enabled", false)) {
        const std::filesystem::path path = config.getString("log.file.path", "logs/aerofleet.log");
        std::error_code ec;
        if (path.has_parent_path()) {
            std::filesystem::create_directories(path.parent_path(), ec);
        }
        const auto maxSize = static_cast<std::size_t>(config.getInt("log.file.max_size_mb", 5)) * 1024U * 1024U;
        const auto maxFiles = static_cast<std::size_t>(config.getInt("log.file.max_files", 3));
        sinks.push_back(
            std::make_shared<spdlog::sinks::rotating_file_sink_mt>(path.string(), maxSize, maxFiles));
    }
    if (sinks.empty()) {
        sinks.push_back(std::make_shared<spdlog::sinks::null_sink_mt>());
    }

    auto logger = std::make_shared<spdlog::logger>(kLoggerName, sinks.begin(), sinks.end());
    logger->set_level(level);
    logger->set_pattern(config.getString("log.pattern", "[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] [%t] %v"));
    logger->flush_on(spdlog::level::warn);

    spdlog::drop(kLoggerName);
    spdlog::set_default_logger(logger);  // also makes spdlog::info(...) use our configuration

    if (!parsedLevel) {
        logger->warn("Unknown log.level '{}', falling back to 'info'", levelText);
    }
    logger->debug("Logging initialised (level={})", spdlog::level::to_string_view(level));
}

spdlog::logger& get() {
    const std::lock_guard<std::mutex> lock{registryMutex()};
    auto logger = spdlog::get(kLoggerName);
    if (!logger) {
        logger = spdlog::stdout_color_mt(kLoggerName);
    }
    return *logger;  // the registry keeps the logger alive
}

void shutdown() {
    spdlog::shutdown();
}

}  // namespace aerofleet::logging
