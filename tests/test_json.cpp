#include <gtest/gtest.h>

#include "aerofleet/net/json.h"
#include "test_helpers.h"

using namespace aerofleet;
using namespace aerofleet::net;
using namespace testing_helpers;

TEST(Json, EscapesSpecialCharacters) {
    EXPECT_EQ(jsonEscape("plain"), "plain");
    EXPECT_EQ(jsonEscape("a\"b\\c\n\t"), "a\\\"b\\\\c\\n\\t");
    EXPECT_EQ(jsonEscape(std::string{"\x01"}), "\\u0001");
}

TEST(Json, SerialisesAnAircraftWithNullOptionals) {
    const auto heli = makeHelicopter("H-1", kMadrid);
    const std::string json = toJson(*heli);

    EXPECT_NE(json.find(R"("id":"H-1")"), std::string::npos);
    EXPECT_NE(json.find(R"("type":"HELICOPTER")"), std::string::npos);
    EXPECT_NE(json.find(R"("callsign":null)"), std::string::npos);
    EXPECT_NE(json.find(R"("mission":null)"), std::string::npos);
    EXPECT_EQ(json.front(), '{');
    EXPECT_EQ(json.back(), '}');
}

TEST(Json, SerialisesOptionalsWhenPresent) {
    auto heli = makeHelicopter("H-1");
    heli->setCallsign("ALPHA");
    ASSERT_TRUE(heli->assignMission(PatrolMission{"N", 1.0}));
    const std::string json = toJson(*heli);

    EXPECT_NE(json.find(R"("callsign":"ALPHA")"), std::string::npos);
    EXPECT_NE(json.find(R"("mission":"PATROL")"), std::string::npos);
    EXPECT_NE(json.find(R"("status":"IN_FLIGHT")"), std::string::npos);
}

TEST(Json, SerialisesStatsAndErrors) {
    Fleet fleet;
    fleet.add(makeFighter("F-1"));
    EXPECT_NE(toJson(fleet.stats()).find(R"("fastest":"F-1")"), std::string::npos);
    EXPECT_NE(toJson(Fleet{}.stats()).find(R"("fastest":null)"), std::string::npos);
    EXPECT_EQ(errorJson("bad \"thing\""), R"({"error":"bad \"thing\""})");
}
