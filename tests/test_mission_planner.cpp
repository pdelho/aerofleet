#include <gtest/gtest.h>

#include "aerofleet/domain/mission_planner.h"
#include "test_helpers.h"

using namespace aerofleet;
using namespace testing_helpers;

TEST(MissionPlanner, ChoosesTheClosestCapableAircraft) {
    Fleet fleet;
    fleet.add(makeHelicopter("H-FAR", kZaragoza));
    fleet.add(makeHelicopter("H-NEAR", kMadrid));
    fleet.add(makeTransport("T-1", kMadrid));  // cannot hover

    MissionPlanner planner{fleet};
    const auto assignment = planner.assign(RescueMission{4, kMadrid});

    ASSERT_TRUE(assignment.has_value());
    EXPECT_EQ(assignment->aircraftId, "H-NEAR");
    EXPECT_NEAR(assignment->distanceToTargetKm, 0.0, 1e-6);
    EXPECT_EQ(fleet.at("H-NEAR").status(), Status::InFlight);
}

TEST(MissionPlanner, BusyAircraftAreSkippedUntilNobodyIsLeft) {
    Fleet fleet;
    fleet.add(makeHelicopter("H-1", kMadrid));
    fleet.add(makeHelicopter("H-2", kZaragoza));  // ~270 km from Madrid: within round-trip range
    MissionPlanner planner{fleet};

    const auto first = planner.assign(RescueMission{2, kMadrid});
    const auto second = planner.assign(RescueMission{2, kMadrid});
    const auto third = planner.assign(RescueMission{2, kMadrid});

    ASSERT_TRUE(first.has_value());
    ASSERT_TRUE(second.has_value());
    EXPECT_EQ(first->aircraftId, "H-1");
    EXPECT_EQ(second->aircraftId, "H-2");
    EXPECT_FALSE(third.has_value());
}

TEST(MissionPlanner, ReturnsNulloptWhenPayloadIsTooHeavy) {
    Fleet fleet;
    fleet.add(makeTransport("T-1", kMadrid));
    MissionPlanner planner{fleet};

    EXPECT_FALSE(planner.assign(TransportMission{1.0e6, kParis}).has_value());
    EXPECT_EQ(fleet.at("T-1").status(), Status::Ready);  // untouched
}

TEST(MissionPlanner, RoundTripMustFitInTheRange) {
    Fleet fleet;
    fleet.add(makeHelicopter("H-1", kMadrid));  // ~830 km range: Paris is ~1050 km away
    MissionPlanner planner{fleet};

    EXPECT_FALSE(planner.assign(RescueMission{1, kParis}).has_value());
}

TEST(MissionPlanner, PatrolTieIsBrokenByTheFastestAircraft) {
    Fleet fleet;
    fleet.add(makeTransport("T-1", kMadrid));
    fleet.add(makeHelicopter("H-1", kMadrid));
    fleet.add(makeFighter("F-1", kMadrid));
    MissionPlanner planner{fleet};

    const auto assignment = planner.assign(PatrolMission{"NORTH", 2.0});
    ASSERT_TRUE(assignment.has_value());
    EXPECT_EQ(assignment->aircraftId, "F-1");
}

TEST(MissionPlanner, CandidatesExcludeAircraftThatAreNotReady) {
    Fleet fleet;
    fleet.add(makeHelicopter("H-1", kMadrid));
    fleet.add(makeHelicopter("H-2", kMadrid)).setStatus(Status::Maintenance);
    const MissionPlanner planner{fleet};

    const auto candidates = planner.candidatesFor(PatrolMission{"N", 1.0});
    ASSERT_EQ(candidates.size(), 1U);
    EXPECT_EQ(candidates.front()->id(), "H-1");
}
