#include <gtest/gtest.h>

#include "aerofleet/utils/string_utils.h"

using namespace aerofleet::utils;

TEST(StringUtils, TrimRemovesSurroundingWhitespace) {
    EXPECT_EQ(trim("  hello \t\r\n"), "hello");
    EXPECT_EQ(trim("   "), "");
    EXPECT_EQ(trim(""), "");
}

TEST(StringUtils, SplitKeepsEmptyPieces) {
    const auto pieces = split("a,,b,", ',');
    ASSERT_EQ(pieces.size(), 4U);
    EXPECT_EQ(pieces[0], "a");
    EXPECT_EQ(pieces[1], "");
    EXPECT_EQ(pieces[2], "b");
    EXPECT_EQ(pieces[3], "");
}

TEST(StringUtils, CaseHelpers) {
    EXPECT_EQ(toLower("AbC"), "abc");
    EXPECT_EQ(toUpper("AbC"), "ABC");
    EXPECT_TRUE(iequals("READY", "ready"));
    EXPECT_FALSE(iequals("READY", "reads"));
}

TEST(StringUtils, ParseNumberIntegral) {
    EXPECT_EQ(parseNumber<int>("42"), 42);
    EXPECT_EQ(parseNumber<int>(" -7 "), -7);
    EXPECT_EQ(parseNumber<int>("4x2"), std::nullopt);
    EXPECT_EQ(parseNumber<int>(""), std::nullopt);
    EXPECT_EQ(parseNumber<int>("3.5"), std::nullopt);
}

TEST(StringUtils, ParseNumberFloatingPoint) {
    ASSERT_TRUE(parseNumber<double>(" 3.5 ").has_value());
    EXPECT_DOUBLE_EQ(*parseNumber<double>(" 3.5 "), 3.5);
    EXPECT_DOUBLE_EQ(*parseNumber<double>("-1e3"), -1000.0);
    EXPECT_EQ(parseNumber<double>("abc"), std::nullopt);
    EXPECT_EQ(parseNumber<double>("1e999"), std::nullopt);  // out of range
}

TEST(StringUtils, JoinWithUsesAFoldExpression) {
    EXPECT_EQ(joinWith(", ", "a", 1, 2.5), "a, 1, 2.5");
    EXPECT_EQ(joinWith("-", "only"), "only");
    EXPECT_EQ(joinWith("-"), "");  // empty pack
}
