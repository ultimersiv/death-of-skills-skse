#pragma once

namespace DeathOfSkills::StressMath
{
// the top of Stress and Fear's scale for what a death adds; that mod itself goes past it
inline constexpr float kMaxStress{100.0f};

float Add(float a_current, float a_amount);
} // namespace DeathOfSkills::StressMath
