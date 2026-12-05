#pragma once

#include <cstdint>

// Orders the server's canonical movement state within the current ownership epoch.
// The first sample of a new epoch establishes a new timeline, regardless of its tick.
struct MovementSnapshotOrder
{
    bool TryAdvance(uint32_t aOwnershipEpoch, uint64_t aTick) noexcept
    {
        if (aOwnershipEpoch == 0)
            return false;

        if (m_ownershipEpoch == aOwnershipEpoch && aTick <= m_latestTick)
            return false;

        m_ownershipEpoch = aOwnershipEpoch;
        m_latestTick = aTick;
        return true;
    }

private:
    uint32_t m_ownershipEpoch{0};
    uint64_t m_latestTick{0};
};
