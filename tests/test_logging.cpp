#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <sstream>

#include "aerofleet/logging/logging.h"

using namespace aerofleet;

namespace {
// Console off => the test run stays quiet.
Config quietConfig(const std::string& extra = "") {
    return Config::fromString("log.console.enabled=false\n" + extra);
}
}  // namespace

TEST(Logging, LevelComesFromConfiguration) {
    logging::init(quietConfig("log.level=debug\n"));
    EXPECT_EQ(logging::get().level(), spdlog::level::debug);

    logging::init(quietConfig("log.level=ERROR\n"));  // case-insensitive
    EXPECT_EQ(logging::get().level(), spdlog::level::err);
}

TEST(Logging, UnknownLevelFallsBackToInfo) {
    logging::init(quietConfig("log.level=verbosest\n"));
    EXPECT_EQ(logging::get().level(), spdlog::level::info);
}

TEST(Logging, WritesToTheConfiguredFile) {
    const auto dir = std::filesystem::temp_directory_path() / "aerofleet_logging_test";
    std::filesystem::remove_all(dir);
    const auto file = dir / "test.log";

    logging::init(quietConfig("log.level=info\nlog.file.enabled=true\nlog.file.path=" + file.string() + "\n"));
    logging::get().info("hello from the logging test {}", 42);
    logging::get().flush();

    ASSERT_TRUE(std::filesystem::exists(file));
    std::ifstream in{file};
    std::stringstream content;
    content << in.rdbuf();
    EXPECT_NE(content.str().find("hello from the logging test 42"), std::string::npos);

    logging::init(quietConfig());  // release the file handle before cleaning up
    std::filesystem::remove_all(dir);
}
