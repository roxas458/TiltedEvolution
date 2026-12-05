#include <catch2/catch.hpp>

#include "../common/MovementSnapshotOrder.h"

#include <limits>

TEST_CASE("Canonical movement snapshot order", "[server.movement_order]")
{
    MovementSnapshotOrder order;

    SECTION("Accepts the first snapshot including tick zero")
    {
        REQUIRE_FALSE(order.TryAdvance(0, 100));
        REQUIRE(order.TryAdvance(1, 0));
        REQUIRE_FALSE(order.TryAdvance(1, 0));
    }

    SECTION("Duplicates and reordered snapshots cannot roll back the latest tick")
    {
        REQUIRE(order.TryAdvance(1, 100));
        REQUIRE(order.TryAdvance(1, 160));
        REQUIRE_FALSE(order.TryAdvance(1, 130));
        REQUIRE_FALSE(order.TryAdvance(1, 160));
        REQUIRE(order.TryAdvance(1, 190));
    }

    SECTION("A new ownership epoch accepts a lower tick")
    {
        REQUIRE(order.TryAdvance(1, 5000));
        REQUIRE(order.TryAdvance(2, 5));
        REQUIRE_FALSE(order.TryAdvance(2, 4));
        REQUIRE(order.TryAdvance(2, 6));
    }

    SECTION("The server can wrap its ownership epoch without rejecting the next snapshot")
    {
        REQUIRE(order.TryAdvance(std::numeric_limits<uint32_t>::max(), 200));
        REQUIRE(order.TryAdvance(1, 0));
        REQUIRE_FALSE(order.TryAdvance(1, 0));
    }

    SECTION("Ordering is independent for each actor")
    {
        MovementSnapshotOrder other;
        REQUIRE(order.TryAdvance(1, 5000));
        REQUIRE(other.TryAdvance(1, 10));
        REQUIRE_FALSE(order.TryAdvance(1, 10));
        REQUIRE(other.TryAdvance(1, 20));
    }
}
