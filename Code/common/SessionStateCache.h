#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>

// Bounded, process-local cache. Keys must identify stable game data, never live entities or player pointers.
template <class Key, class Value> class SessionStateCache
{
public:
    SessionStateCache(std::size_t aCapacity, uint64_t aLifetime) noexcept
        : m_capacity(aCapacity), m_lifetime(aLifetime)
    {
    }

    void Prune(uint64_t aNow)
    {
        for (auto it = m_entries.begin(); it != m_entries.end();)
        {
            if (aNow < it->second.SavedAt || aNow - it->second.SavedAt >= m_lifetime)
                it = m_entries.erase(it);
            else
                ++it;
        }
    }

    void Put(const Key& acKey, const Value& acValue, uint64_t aNow)
    {
        if (m_capacity == 0 || m_lifetime == 0)
            return;
        Prune(aNow);
        if (!m_entries.contains(acKey) && m_entries.size() >= m_capacity)
        {
            const auto oldest = std::min_element(m_entries.begin(), m_entries.end(), [](const auto& a, const auto& b)
            {
                return a.second.SavedAt < b.second.SavedAt;
            });
            m_entries.erase(oldest);
        }
        m_entries.insert_or_assign(acKey, Entry{acValue, aNow});
    }

    std::optional<Value> Take(const Key& acKey, uint64_t aNow)
    {
        Prune(aNow);
        const auto it = m_entries.find(acKey);
        if (it == m_entries.end())
            return std::nullopt;
        auto value = it->second.State;
        m_entries.erase(it);
        return value;
    }

    void Clear() noexcept { m_entries.clear(); }
    std::size_t Size() const noexcept { return m_entries.size(); }

private:
    struct Entry
    {
        Value State;
        uint64_t SavedAt;
    };
    std::map<Key, Entry> m_entries{};
    std::size_t m_capacity;
    uint64_t m_lifetime;
};
