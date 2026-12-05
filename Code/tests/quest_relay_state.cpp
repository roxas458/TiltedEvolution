#include <catch2/catch.hpp>

#include "../common/QuestRelayState.h"

TEST_CASE("Party quest lifecycle does not reset stage deduplication on repeated starts", "[server.quest_relay]")
{
    QuestRelayState state;

    SECTION("Duplicate start preserves previously relayed stages")
    {
        REQUIRE(state.AcceptStart());
        REQUIRE(state.AcceptStage(20));
        REQUIRE_FALSE(state.AcceptStart());
        REQUIRE_FALSE(state.AcceptStage(20));
        REQUIRE(state.AcceptStage(10));
    }

    SECTION("A stage received before the start is not forgotten")
    {
        REQUIRE(state.AcceptStage(10));
        REQUIRE(state.AcceptStart());
        REQUIRE_FALSE(state.AcceptStage(10));
    }

    SECTION("Stop is relayed once and allows a new run")
    {
        REQUIRE(state.AcceptStart());
        REQUIRE(state.AcceptStage(10));
        REQUIRE(state.AcceptStop());
        REQUIRE_FALSE(state.AcceptStop());
        REQUIRE(state.AcceptStart());
        REQUIRE(state.AcceptStage(10));
    }

    SECTION("A stage can begin a run without a separate start event")
    {
        REQUIRE(state.AcceptStop());
        REQUIRE(state.AcceptStage(10));
        REQUIRE_FALSE(state.AcceptStage(10));
        REQUIRE(state.AcceptStop());
    }

    SECTION("Different quests and parties keep independent histories")
    {
        QuestRelayState other;
        REQUIRE(state.AcceptStage(10));
        REQUIRE(other.AcceptStage(10));
        REQUIRE_FALSE(state.AcceptStage(10));
        REQUIRE_FALSE(other.AcceptStage(10));
    }
}
