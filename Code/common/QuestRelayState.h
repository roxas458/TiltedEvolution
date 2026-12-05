#pragma once

#include <cstdint>
#include <set>

// Tracks events relayed for one quest in one party. Stage numbers need not arrive in ascending order.
struct QuestRelayState
{
    bool AcceptStart() noexcept
    {
        if (m_started)
            return false;

        m_started = true;
        m_stopped = false;
        // A stage may have arrived before its start event. Keep that stage history.
        return true;
    }

    bool AcceptStage(uint16_t aStage) noexcept
    {
        // Some quests begin by setting a stage without a separate start event.
        m_stopped = false;
        return m_stages.insert(aStage).second;
    }

    bool AcceptStop() noexcept
    {
        if (m_stopped)
            return false;

        m_stopped = true;
        m_started = false;
        m_stages.clear();
        return true;
    }

private:
    bool m_started{false};
    bool m_stopped{false};
    std::set<uint16_t> m_stages{};
};
