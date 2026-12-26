#include "streak.h"

#include <algorithm>

bool DeathOfSkills::Streak::SleepResets(float a_hours, bool a_interrupted, float a_minHours)
{
    return !a_interrupted && a_hours + kSleepTolerance >= a_minHours;
}

std::int32_t DeathOfSkills::Streak::Multiplier(std::uint32_t a_deaths, std::int32_t a_max)
{
    const auto cap = static_cast<std::uint32_t>((std::max)(a_max, 1));
    return static_cast<std::int32_t>(std::clamp<std::uint32_t>(a_deaths, 1, cap));
}
