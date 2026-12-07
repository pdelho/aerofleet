#include <gtest/gtest.h>
#include <httplib.h>

#include <atomic>
#include <memory>
#include <thread>
#include <vector>

#include "aerofleet/net/fleet_server.h"
#include "test_helpers.h"

using namespace aerofleet;
using namespace testing_helpers;

/// Integration test: starts the REAL server on a free port and talks to it with an HTTP client.
class FleetServerTest : public ::testing::Test {
protected:
    void SetUp() override {
        fleet_.add(makeTransport("S-TRANS", kMadrid)).setFuel(10000.0);
        fleet_.add(makeHelicopter("S-HELI", kMadrid));
        server_ = std::make_unique<FleetServer>(fleet_, "127.0.0.1", 0);  // port 0 = any free port
        server_->start();
    }
    void TearDown() override { server_->stop(); }

    httplib::Client client() const { return httplib::Client{"127.0.0.1", server_->port()}; }

    Fleet fleet_;
    std::unique_ptr<FleetServer> server_;
};

TEST_F(FleetServerTest, HealthEndpoint) {
    auto cli = client();
    const auto res = cli.Get("/health");
    ASSERT_TRUE(static_cast<bool>(res));
    EXPECT_EQ(res->status, 200);
    EXPECT_NE(res->body.find(R"("status":"UP")"), std::string::npos);
    EXPECT_NE(res->body.find(R"("aircraft":2)"), std::string::npos);
}

TEST_F(FleetServerTest, ListsAndFetchesAircraft) {
    auto cli = client();

    const auto list = cli.Get("/aircraft");
    ASSERT_TRUE(static_cast<bool>(list));
    EXPECT_EQ(list->status, 200);
    EXPECT_EQ(list->body.front(), '[');
    EXPECT_NE(list->body.find("S-TRANS"), std::string::npos);
    EXPECT_NE(list->body.find("S-HELI"), std::string::npos);

    const auto one = cli.Get("/aircraft/S-HELI");
    ASSERT_TRUE(static_cast<bool>(one));
    EXPECT_EQ(one->status, 200);
    EXPECT_NE(one->body.find(R"("type":"HELICOPTER")"), std::string::npos);

    const auto missing = cli.Get("/aircraft/NOPE");
    ASSERT_TRUE(static_cast<bool>(missing));
    EXPECT_EQ(missing->status, 404);
}

TEST_F(FleetServerTest, RefuelChangesTheFleetAndValidatesInput) {
    auto cli = client();

    const auto ok = cli.Post("/aircraft/S-TRANS/refuel?liters=100", "", "text/plain");
    ASSERT_TRUE(static_cast<bool>(ok));
    EXPECT_EQ(ok->status, 200);
    EXPECT_NE(ok->body.find(R"("addedL":100.0)"), std::string::npos);
    EXPECT_DOUBLE_EQ(fleet_.at("S-TRANS").fuelL(), 10100.0);

    const auto bad = cli.Post("/aircraft/S-TRANS/refuel?liters=abc", "", "text/plain");
    ASSERT_TRUE(static_cast<bool>(bad));
    EXPECT_EQ(bad->status, 400);

    const auto unknown = cli.Post("/aircraft/NOPE/refuel?liters=10", "", "text/plain");
    ASSERT_TRUE(static_cast<bool>(unknown));
    EXPECT_EQ(unknown->status, 404);
}

TEST_F(FleetServerTest, PatrolMissionsAreAssignedUntilTheFleetIsBusy) {
    auto cli = client();

    const auto first = cli.Post("/missions/patrol?area=NORTH&hours=2", "", "text/plain");
    ASSERT_TRUE(static_cast<bool>(first));
    EXPECT_EQ(first->status, 200);
    EXPECT_NE(first->body.find(R"("aircraft":"S-TRANS")"), std::string::npos);  // faster => wins the tie

    const auto second = cli.Post("/missions/patrol?area=SOUTH", "", "text/plain");
    ASSERT_TRUE(static_cast<bool>(second));
    EXPECT_NE(second->body.find(R"("aircraft":"S-HELI")"), std::string::npos);

    const auto third = cli.Post("/missions/patrol?area=EAST", "", "text/plain");
    ASSERT_TRUE(static_cast<bool>(third));
    EXPECT_EQ(third->status, 409);  // nobody left

    const auto done = cli.Post("/aircraft/S-HELI/complete", "", "text/plain");
    ASSERT_TRUE(static_cast<bool>(done));
    EXPECT_EQ(done->status, 200);
    EXPECT_EQ(fleet_.at("S-HELI").status(), Status::Ready);
}

TEST_F(FleetServerTest, TransportMissionValidatesParameters) {
    auto cli = client();

    const auto missingParams = cli.Post("/missions/transport?cargo_kg=100", "", "text/plain");
    ASSERT_TRUE(static_cast<bool>(missingParams));
    EXPECT_EQ(missingParams->status, 400);

    const auto badCoordinates = cli.Post("/missions/transport?cargo_kg=100&lat=95&lon=0", "", "text/plain");
    ASSERT_TRUE(static_cast<bool>(badCoordinates));
    EXPECT_EQ(badCoordinates->status, 400);

    const auto ok = cli.Post("/missions/transport?cargo_kg=1000&lat=40.5&lon=-3.5", "", "text/plain");
    ASSERT_TRUE(static_cast<bool>(ok));
    EXPECT_EQ(ok->status, 200);
}

TEST_F(FleetServerTest, StatsEndpoint) {
    auto cli = client();
    const auto res = cli.Get("/stats");
    ASSERT_TRUE(static_cast<bool>(res));
    EXPECT_EQ(res->status, 200);
    EXPECT_NE(res->body.find(R"("total":2)"), std::string::npos);
    EXPECT_NE(res->body.find(R"("helicopters":1)"), std::string::npos);
}

TEST_F(FleetServerTest, HandlesConcurrentReadersAndWriters) {
    constexpr int kThreads = 8;
    constexpr int kRequestsPerThread = 20;
    std::atomic<int> okResponses{0};

    std::vector<std::thread> workers;
    workers.reserve(kThreads);
    for (int t = 0; t < kThreads; ++t) {
        workers.emplace_back([this, t, &okResponses] {
            httplib::Client cli{"127.0.0.1", server_->port()};  // one client per thread
            for (int i = 0; i < kRequestsPerThread; ++i) {
                // Even threads read (shared lock), odd threads write (exclusive lock).
                const auto res = (t % 2 == 0) ? cli.Get("/aircraft")
                                              : cli.Post("/aircraft/S-HELI/refuel?liters=1", "", "text/plain");
                if (res && res->status == 200) {
                    ++okResponses;
                }
            }
        });
    }
    for (std::thread& worker : workers) {
        worker.join();
    }
    EXPECT_EQ(okResponses.load(), kThreads * kRequestsPerThread);
}
