#include <gtest/gtest.h>

#include <memory>

#include "test_helpers.h"

using namespace aerofleet;
using namespace testing_helpers;

TEST(Aircraft, PolymorphismThroughBasePointer) {
    std::unique_ptr<Aircraft> a = makeHelicopter("H");
    std::unique_ptr<Aircraft> b = makeTransport("T");
    std::unique_ptr<Aircraft> c = makeFighter("F");

    EXPECT_EQ(a->type(), "HELICOPTER");
    EXPECT_EQ(b->type(), "AIRPLANE");
    EXPECT_EQ(c->type(), "FIGHTER");
    EXPECT_GT(c->maxSpeedKmh(), b->maxSpeedKmh());  // virtual dispatch on maxSpeedKmh()
}

TEST(Aircraft, DescribeExtendsBaseDescription) {
    const auto fighter = makeFighter("F-1");
    const std::string text = fighter->describe();
    EXPECT_NE(text.find("F-1"), std::string::npos);
    EXPECT_NE(text.find("weaponStations=12"), std::string::npos);  // added by FighterJet
    EXPECT_NE(text.find("maxMach"), std::string::npos);            // added by Airplane
}

TEST(Aircraft, CapabilitiesDependOnPlatform) {
    const auto heli = makeHelicopter("H");
    const auto plane = makeTransport("T");
    const auto jet = makeFighter("F");

    const Mission rescue = RescueMission{5, kMadrid};
    const Mission patrol = PatrolMission{"N", 1.0};
    const Mission lightCargo = TransportMission{1000.0, kMadrid};
    const Mission heavyCargo = TransportMission{10000.0, kMadrid};

    EXPECT_TRUE(heli->canPerform(rescue));
    EXPECT_FALSE(plane->canPerform(rescue));  // no hover
    EXPECT_TRUE(jet->canPerform(patrol));
    EXPECT_FALSE(jet->canPerform(lightCargo));
    EXPECT_TRUE(plane->canPerform(heavyCargo));
    EXPECT_FALSE(heli->canPerform(heavyCargo));  // 2 t payload only
}

TEST(Aircraft, RescueIsLimitedByPassengerWeight) {
    const auto heli = makeHelicopter("H");               // 2000 kg payload, 90 kg per person
    EXPECT_TRUE(heli->canPerform(RescueMission{22, kMadrid}));   // 1980 kg
    EXPECT_FALSE(heli->canPerform(RescueMission{23, kMadrid}));  // 2070 kg
}

TEST(Aircraft, MissionLifecycle) {
    auto heli = makeHelicopter("H");
    ASSERT_EQ(heli->status(), Status::Ready);

    EXPECT_TRUE(heli->assignMission(PatrolMission{"N", 1.0}));
    EXPECT_EQ(heli->status(), Status::InFlight);
    ASSERT_TRUE(heli->mission().has_value());
    EXPECT_EQ(missionName(*heli->mission()), "PATROL");

    EXPECT_FALSE(heli->assignMission(PatrolMission{"S", 1.0}));  // busy

    heli->completeMission();
    EXPECT_EQ(heli->status(), Status::Ready);
    EXPECT_FALSE(heli->mission().has_value());
}

TEST(Aircraft, RejectsMissionWhenNotReadyOrNotCapable) {
    auto plane = makeTransport("T");
    EXPECT_FALSE(plane->assignMission(RescueMission{1, kMadrid}));  // not capable
    EXPECT_EQ(plane->status(), Status::Ready);

    plane->setStatus(Status::Maintenance);
    EXPECT_FALSE(plane->assignMission(PatrolMission{"N", 1.0}));  // not ready
}

TEST(Aircraft, RefuelNeverExceedsCapacity) {
    auto heli = makeHelicopter("H");
    heli->setFuel(900.0);
    EXPECT_DOUBLE_EQ(heli->refuel(500.0), 100.0);  // only 100 L fit
    EXPECT_DOUBLE_EQ(heli->fuelL(), 1000.0);
    EXPECT_DOUBLE_EQ(heli->refuel(50.0), 0.0);     // already full
    EXPECT_DOUBLE_EQ(heli->refuel(-10.0), 0.0);    // nonsense input is ignored
}

TEST(Aircraft, SetFuelIsClamped) {
    auto heli = makeHelicopter("H");
    heli->setFuel(-5.0);
    EXPECT_DOUBLE_EQ(heli->fuelL(), 0.0);
    heli->setFuel(99999.0);
    EXPECT_DOUBLE_EQ(heli->fuelL(), heli->fuelCapacityL());
}

TEST(Aircraft, RangeScalesWithFuel) {
    auto heli = makeHelicopter("H");  // 1000 L / 250 Lph = 4 h * 0.8 * 260 km/h
    EXPECT_NEAR(heli->rangeKm(), 832.0, 0.5);
    heli->setFuel(500.0);
    EXPECT_NEAR(heli->rangeKm(), 416.0, 0.5);
    EXPECT_DOUBLE_EQ(heli->fuelRatio(), 0.5);
}

TEST(Aircraft, FluentSettersReturnTheSameObject) {
    auto heli = makeHelicopter("H");
    Aircraft& chained = heli->setCallsign("ALPHA").setStatus(Status::Grounded).setFuel(10.0);

    EXPECT_EQ(&chained, heli.get());  // *this was returned by reference, not a copy
    EXPECT_EQ(heli->callsign(), "ALPHA");
    EXPECT_EQ(heli->status(), Status::Grounded);
    EXPECT_DOUBLE_EQ(heli->fuelL(), 10.0);
}

TEST(Aircraft, CloneIsAnIndependentDeepCopyOfTheSameDynamicType) {
    const auto original = makeFighter("F");
    original->setCallsign("VIPER");

    const std::unique_ptr<Aircraft> copy = original->clone();
    EXPECT_NE(copy.get(), original.get());
    EXPECT_EQ(copy->type(), "FIGHTER");
    EXPECT_NE(dynamic_cast<FighterJet*>(copy.get()), nullptr);  // not sliced to Airplane
    EXPECT_EQ(copy->callsign(), "VIPER");

    copy->setFuel(0.0);
    EXPECT_GT(original->fuelL(), 0.0);  // changing the copy leaves the original alone
}
