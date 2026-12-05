#include <catch2/catch.hpp>

#include "../common/SessionStateCache.h"

TEST_CASE("Bounded reconnect state cache", "[common.session_cache]")
{
    SessionStateCache<int, int> cache(2, 100);

    SECTION("State is restored once within the grace period")
    {
        cache.Put(1, 42, 1000);
        const auto value = cache.Take(1, 1099);
        REQUIRE(value);
        REQUIRE(*value == 42);
        REQUIRE_FALSE(cache.Take(1, 1099));
    }

    SECTION("Expired state is not restored")
    {
        cache.Put(1, 42, 1000);
        REQUIRE_FALSE(cache.Take(1, 1100));
        REQUIRE(cache.Size() == 0);
    }

    SECTION("Oldest entry is evicted at capacity")
    {
        cache.Put(1, 11, 1000);
        cache.Put(2, 22, 1001);
        cache.Put(3, 33, 1002);
        REQUIRE(cache.Size() == 2);
        REQUIRE_FALSE(cache.Take(1, 1002));
        REQUIRE(cache.Take(2, 1002).value() == 22);
        REQUIRE(cache.Take(3, 1002).value() == 33);
    }

    SECTION("Replacing an entry refreshes its lifetime")
    {
        cache.Put(1, 11, 1000);
        cache.Put(1, 22, 1050);
        REQUIRE(cache.Take(1, 1120).value() == 22);
    }

    SECTION("Clock rollback and reset invalidate old state")
    {
        cache.Put(1, 11, 1000);
        REQUIRE_FALSE(cache.Take(1, 999));
        cache.Put(2, 22, 1000);
        cache.Clear();
        REQUIRE(cache.Size() == 0);
    }
}
