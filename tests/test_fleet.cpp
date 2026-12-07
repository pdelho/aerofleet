#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>

#include "aerofleet/domain/fleet.h"
#include "test_helpers.h"

using namespace aerofleet;
using namespace testing_helpers;

namespace {
Fleet makeFleet() {
    Fleet fleet;
    fleet.add(makeTransport("T-1", kMadrid));
    fleet.add(makeHelicopter("H-1", kZaragoza));
    fleet.add(makeFighter("F-1", kParis));
    return fleet;  // move-only type returned by value
}
}  // namespace

TEST(Fleet, AddTransfersOwnership) {
    Fleet fleet;
    auto plane = makeTransport("T-1");
    Aircraft& stored = fleet.add(std::move(plane));

    EXPECT_EQ(plane, nullptr);  // moved-from unique_ptr is empty
    EXPECT_EQ(fleet.size(), 1U);
    EXPECT_EQ(stored.id(), "T-1");
}

TEST(Fleet, RejectsNullAndDuplicates) {
    Fleet fleet;
    EXPECT_THROW(fleet.add(nullptr), std::invalid_argument);

    fleet.add(makeTransport("T-1"));
    EXPECT_THROW(fleet.add(makeTransport("T-1")), std::invalid_argument);
    EXPECT_EQ(fleet.size(), 1U);
}

TEST(Fleet, FindReturnsPointerOrNull) {
    const Fleet fleet = makeFleet();
    const Aircraft* found = fleet.find("H-1");
    ASSERT_NE(found, nullptr);
    EXPECT_EQ(found->type(), "HELICOPTER");
    EXPECT_EQ(fleet.find("NOPE"), nullptr);
}

TEST(Fleet, AtReturnsReferenceOrThrows) {
    Fleet fleet = makeFleet();
    fleet.at("T-1").setCallsign("ATLAS");  // mutable reference
    EXPECT_EQ(fleet.at("T-1").callsign(), "ATLAS");
    EXPECT_THROW((void)fleet.at("NOPE"), std::out_of_range);
}

TEST(Fleet, NearestToUsesGreatCircleDistance) {
    const Fleet fleet = makeFleet();
    const Aircraft* nearest = fleet.nearestTo(Position{41.0, -1.5, 0.0});  // close to Zaragoza
    ASSERT_NE(nearest, nullptr);
    EXPECT_EQ(nearest->id(), "H-1");

    const Fleet empty;
    EXPECT_EQ(empty.nearestTo(kMadrid), nullptr);
}

TEST(Fleet, FilterAndForEach) {
    Fleet fleet = makeFleet();

    const auto fast = fleet.filter([](const Aircraft& a) { return a.maxSpeedKmh() > 1000.0; });
    ASSERT_EQ(fast.size(), 1U);
    EXPECT_EQ(fast.front()->id(), "F-1");

    fleet.forEach([](Aircraft& a) { a.setStatus(Status::Grounded); });  // mutable overload
    int grounded = 0;
    std::as_const(fleet).forEach([&grounded](const Aircraft& a) { grounded += a.status() == Status::Grounded; });
    EXPECT_EQ(grounded, 3);
}

TEST(Fleet, StatsCountsTypesAndFindsFastest) {
    Fleet fleet = makeFleet();
    fleet.at("T-1").setFuel(0.0);  // 0 %, the others stay at 100 %

    const FleetStats stats = fleet.stats();
    EXPECT_EQ(stats.total, 3U);
    EXPECT_EQ(stats.helicopters, 1U);
    EXPECT_EQ(stats.airplanes, 2U);  // transport + fighter
    EXPECT_NEAR(stats.averageFuelRatio, 2.0 / 3.0, 1e-9);
    EXPECT_EQ(stats.fastest, "F-1");
}

TEST(Fleet, StatsOfEmptyFleet) {
    const FleetStats stats = Fleet{}.stats();
    EXPECT_EQ(stats.total, 0U);
    EXPECT_FALSE(stats.fastest.has_value());
    EXPECT_DOUBLE_EQ(stats.averageFuelRatio, 0.0);
}
