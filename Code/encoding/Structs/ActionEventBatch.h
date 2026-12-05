#pragma once

#include <Structs/ActionEvent.h>

// One actor's reliable actions, scoped to the ownership generation that produced them.
struct ActionEventBatch
{
    uint32_t OwnershipEpoch{};
    Vector<ActionEvent> Actions{};

    bool operator==(const ActionEventBatch& acRhs) const noexcept
    {
        return OwnershipEpoch == acRhs.OwnershipEpoch && Actions == acRhs.Actions;
    }
};
