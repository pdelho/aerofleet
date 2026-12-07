#include <gtest/gtest.h>

#include <cstdlib>

#include "aerofleet/config/config.h"
#include "aerofleet/core/errors.h"
#include "test_helpers.h"

using namespace aerofleet;

TEST(Config, ParsesKeyValuesCommentsAndWhitespace) {
    const Config config = Config::fromString(
        "# a comment\n"
        "; another comment\n"
        "\n"
        "  log.level =  debug  \n"
        "pattern=a=b=c\n"
        "server.port=9090\r\n");

    EXPECT_EQ(config.size(), 3U);
    EXPECT_EQ(config.getString("log.level", "info"), "debug");
    EXPECT_EQ(config.getString("pattern", ""), "a=b=c");  // only the first '=' splits
    EXPECT_EQ(config.getInt("server.port", 0), 9090);
}

TEST(Config, DefaultsAreUsedForMissingKeys) {
    const Config config = Config::fromString("");
    EXPECT_FALSE(config.get("nothing").has_value());
    EXPECT_EQ(config.getString("nothing", "fallback"), "fallback");
    EXPECT_EQ(config.getInt("nothing", 7), 7);
    EXPECT_DOUBLE_EQ(config.getDouble("nothing", 1.5), 1.5);
    EXPECT_TRUE(config.getBool("nothing", true));
}

TEST(Config, BooleanSpellings) {
    const Config config = Config::fromString("a=TRUE\nb=off\nc=1\nd=No\ne=maybe\n");
    EXPECT_TRUE(config.getBool("a", false));
    EXPECT_FALSE(config.getBool("b", true));
    EXPECT_TRUE(config.getBool("c", false));
    EXPECT_FALSE(config.getBool("d", true));
    EXPECT_THROW((void)config.getBool("e", false), ConfigError);
}

TEST(Config, InvalidNumbersThrow) {
    const Config config = Config::fromString("port=eighty\nratio=x\n");
    EXPECT_THROW((void)config.getInt("port", 1), ConfigError);
    EXPECT_THROW((void)config.getDouble("ratio", 1.0), ConfigError);
}

TEST(Config, MalformedContentThrows) {
    EXPECT_THROW((void)Config::fromString("this line has no equals"), ConfigError);
    EXPECT_THROW((void)Config::fromString("=value-without-key"), ConfigError);
}

TEST(Config, MissingFileThrows) {
    EXPECT_THROW((void)Config::fromFile("/definitely/not/here.properties"), ConfigError);
}

TEST(Config, LoadsTheShippedConfigurationFile) {
    const auto path = std::filesystem::path{AEROFLEET_TEST_DATA_DIR} / ".." / ".." / "config" / "app.properties";
    const Config config = Config::fromFile(path);
    EXPECT_TRUE(config.get("log.level").has_value());
    EXPECT_GT(config.getInt("server.port", 0), 0);
}

#ifndef _WIN32
TEST(Config, EnvironmentVariablesOverrideTheFile) {
    const Config config = Config::fromString("log.level=info\n");
    ASSERT_EQ(::setenv("AEROFLEET_LOG_LEVEL", "trace", 1), 0);
    EXPECT_EQ(config.getString("log.level", "x"), "trace");
    ASSERT_EQ(::unsetenv("AEROFLEET_LOG_LEVEL"), 0);
    EXPECT_EQ(config.getString("log.level", "x"), "info");
}
#endif
