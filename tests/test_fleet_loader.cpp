#include <gtest/gtest.h>

#include "aerofleet/core/errors.h"
#include "aerofleet/io/fleet_loader.h"
#include "test_helpers.h"

using namespace aerofleet;
using testing_helpers::fixture;

TEST(FleetLoader, LoadsAirplanesAndCreatesFighterJetsByRole) {
    const auto airplanes = loadAirplanes(fixture("planes_test.csv"));
    ASSERT_EQ(airplanes.size(), 3U);

    const Airplane& transport = *airplanes[0];
    EXPECT_EQ(transport.id(), "T-TRANS");
    EXPECT_EQ(transport.callsign(), "TRANS1");
    EXPECT_DOUBLE_EQ(transport.fuelL(), 25000.0);  // explicit fuel_l
    EXPECT_DOUBLE_EQ(transport.position().latitudeDeg, 40.0);

    // The factory returns Airplane pointers, but the dynamic type of row 2 is FighterJet.
    const auto* fighter = dynamic_cast<const FighterJet*>(airplanes[1].get());
    ASSERT_NE(fighter, nullptr);
    EXPECT_EQ(fighter->weaponStations(), 12);
    EXPECT_DOUBLE_EQ(fighter->fuelL(), fighter->fuelCapacityL());  // empty fuel_l => full tank
    EXPECT_FALSE(fighter->callsign().has_value());

    const Airplane& grounded = *airplanes[2];
    EXPECT_EQ(grounded.name(), "Test, Grounded");  // quoted comma survived
    EXPECT_EQ(grounded.status(), Status::Maintenance);
}

TEST(FleetLoader, LoadsHelicopters) {
    const auto helicopters = loadHelicopters(fixture("helicopters_test.csv"));
    ASSERT_EQ(helicopters.size(), 2U);
    EXPECT_FALSE(helicopters[0]->navalCapable());
    EXPECT_TRUE(helicopters[1]->navalCapable());
    EXPECT_DOUBLE_EQ(helicopters[1]->fuelL(), 1000.0);
    EXPECT_EQ(helicopters[1]->callsign(), "NAVAL1");
}

TEST(FleetLoader, LoadFleetMergesBothFilesConcurrently) {
    const Fleet fleet = loadFleet(fixture("planes_test.csv"), fixture("helicopters_test.csv"));
    EXPECT_EQ(fleet.size(), 5U);
    EXPECT_NE(fleet.find("T-FIGHT"), nullptr);
    EXPECT_NE(fleet.find("T-NAVAL"), nullptr);
    EXPECT_EQ(fleet.stats().helicopters, 2U);
}

TEST(FleetLoader, ReportsInvalidNumbersWithContext) {
    try {
        (void)loadAirplanes(fixture("bad_number.csv"));
        FAIL() << "expected DataError";
    } catch (const DataError& error) {
        const std::string message = error.what();
        EXPECT_NE(message.find("wingspan_m"), std::string::npos);
        EXPECT_NE(message.find("forty"), std::string::npos);
    }
}

TEST(FleetLoader, RaggedRowsAreRejected) {
    EXPECT_THROW((void)loadAirplanes(fixture("ragged.csv")), DataError);
}

TEST(FleetLoader, MissingFilesAreRejected) {
    EXPECT_THROW((void)loadAirplanes(fixture("nope.csv")), DataError);
    // The exception thrown inside the std::async worker crosses the thread boundary:
    EXPECT_THROW((void)loadFleet(fixture("planes_test.csv"), fixture("nope.csv")), DataError);
}
