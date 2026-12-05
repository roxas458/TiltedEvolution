#include <catch2/catch.hpp>

#include "../common/WorldTime.h"

#include <limits>

TEST_CASE("World clock conversion", "[common.world_time]")
{
    SECTION("All 1440 minute values round trip")
    {
        for (int hour = 0; hour < 24; ++hour)
        {
            for (int minute = 0; minute < 60; ++minute)
            {
                const auto time = WorldTime::FromGameHour(WorldTime::ToGameHour(hour, minute));
                REQUIRE(time.first == hour);
                REQUIRE(time.second == minute);
            }
        }
    }

    SECTION("Midnight and nearest minute normalization")
    {
        REQUIRE(WorldTime::FromGameHour(24.f).first == 0);
        REQUIRE(WorldTime::FromGameHour(23.999f).second == 0);
        REQUIRE(WorldTime::FromGameHour(-0.5f).first == 23);
        REQUIRE(WorldTime::FromGameHour(-0.5f).second == 30);
    }

    SECTION("Invalid requests are rejected before changing time or scale")
    {
        REQUIRE(WorldTime::IsValidClock(23, 59, 20.f));
        REQUIRE(WorldTime::IsValidClock(0, 0, 0.f));
        REQUIRE_FALSE(WorldTime::IsValidClock(24, 0, 20.f));
        REQUIRE_FALSE(WorldTime::IsValidClock(12, 60, 20.f));
        REQUIRE_FALSE(WorldTime::IsValidClock(12, 0, -1.f));
        REQUIRE_FALSE(WorldTime::IsValidClock(12, 0, 1001.f));
        REQUIRE_FALSE(WorldTime::IsValidClock(12, 0, std::numeric_limits<float>::quiet_NaN()));
    }
}
