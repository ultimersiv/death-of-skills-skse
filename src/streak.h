#pragma once

#include <cstdint>

namespace DeathOfSkills::Streak
{
// sleep is timed in game hours, which come out a hair short of what was asked for
inline constexpr float kSleepTolerance{0.1f};

bool SleepResets(float a_hours, bool a_interrupted, float a_minHours);

// how many times a death's cost applies; a_deaths counts this death too
std::int32_t Multiplier(std::uint32_t a_deaths, std::int32_t a_max);
} // namespace DeathOfSkills::Streak
