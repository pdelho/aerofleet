#include <gtest/gtest.h>

#include "aerofleet/domain/mission.h"
#include "test_helpers.h"

using namespace aerofleet;
using namespace testing_helpers;

TEST(Mission, NamesComeFromTheActiveAlternative) {
    EXPECT_EQ(missionName(PatrolMission{"N", 1.0}), "PATROL");
    EXPECT_EQ(missionName(TransportMission{100.0, kMadrid}), "TRANSPORT");
    EXPECT_EQ(missionName(RescueMission{2, kMadrid}), "RESCUE");
}

TEST(Mission, DescribeMentionsKeyData) {
    const std::string text = describe(Mission{PatrolMission{"ALBORAN", 2.5}});
    EXPECT_NE(text.find("ALBORAN"), std::string::npos);
    EXPECT_NE(text.find("2.5"), std::string::npos);
}

TEST(Mission, TargetIsOptional) {
    EXPECT_FALSE(targetOf(PatrolMission{"N", 1.0}).has_value());

    const auto target = targetOf(TransportMission{100.0, kParis});
    ASSERT_TRUE(target.has_value());
    EXPECT_DOUBLE_EQ(target->latitudeDeg, kParis.latitudeDeg);
}

TEST(Mission, VariantAccessApis) {
    Mission mission = RescueMission{3, kMadrid};
    EXPECT_TRUE(std::holds_alternative<RescueMission>(mission));
    EXPECT_EQ(mission.index(), 2U);

    // get_if returns a pointer: nullptr when the alternative is not the active one.
    EXPECT_EQ(std::get_if<PatrolMission>(&mission), nullptr);
    const auto* rescue = std::get_if<RescueMission>(&mission);
    ASSERT_NE(rescue, nullptr);
    EXPECT_EQ(rescue->persons, 3);

    EXPECT_THROW((void)std::get<PatrolMission>(mission), std::bad_variant_access);
}
