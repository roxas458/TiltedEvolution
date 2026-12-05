#pragma once

#include <cmath>
#include <utility>

namespace WorldTime
{
inline bool IsValidClock(int aHours, int aMinutes, float aScale) noexcept
{
    return aHours >= 0 && aHours < 24 && aMinutes >= 0 && aMinutes < 60
        && std::isfinite(aScale) && aScale >= 0.f && aScale <= 1000.f;
}

inline float ToGameHour(int aHours, int aMinutes) noexcept
{
    return static_cast<float>(aHours) + static_cast<float>(aMinutes) / 60.f;
}

inline std::pair<int, int> FromGameHour(float aTime) noexcept
{
    if (!std::isfinite(aTime))
        return {0, 0};

    const float normalized = std::fmod(aTime, 24.f);
    const int minutes = static_cast<int>(std::lround((normalized < 0.f ? normalized + 24.f : normalized) * 60.f)) % 1440;
    return {minutes / 60, minutes % 60};
}
} // namespace WorldTime
