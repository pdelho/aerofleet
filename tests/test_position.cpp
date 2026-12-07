#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <vector>

#include "aerofleet/core/position.h"
#include "test_helpers.h"

using namespace aerofleet;
using namespace testing_helpers;

TEST(Position, DistanceMadridParisIsAboutThousandKm) {
    EXPECT_NEAR(distanceKm(kMadrid, kParis), 1053.0, 15.0);
}

TEST(Position, DistanceToItselfIsZeroAndSymmetric) {
    EXPECT_DOUBLE_EQ(distanceKm(kMadrid, kMadrid), 0.0);
    EXPECT_DOUBLE_EQ(distanceKm(kMadrid, kParis), distanceKm(kParis, kMadrid));
}

TEST(Position, Validity) {
    EXPECT_TRUE(isValid(kMadrid));
    EXPECT_FALSE(isValid(Position{91.0, 0.0, 0.0}));
    EXPECT_FALSE(isValid(Position{0.0, 181.0, 0.0}));
}

TEST(Position, HeapAndVectorAllocationsRespectAlignas) {
    // C++17 aligned new: make_unique and vector must honour alignas(32).
    const auto single = std::make_unique<Position>();
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(single.get()) % alignof(Position), 0U);

    const std::vector<Position> many(16);
    for (const Position& p : many) {
        EXPECT_EQ(reinterpret_cast<std::uintptr_t>(&p) % alignof(Position), 0U);
    }
    EXPECT_EQ(alignof(Position), 32U);
}
