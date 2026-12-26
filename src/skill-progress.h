#pragma once

#include <optional>

namespace DeathOfSkills::SkillProgress
{
// the per-skill and global values the game levels a skill with
struct Curve
{
    float improveMult;
    float improveOffset;
    float exponent;
};

// skill xp needed to go from a_level to the next, the way vanilla works it out
float Threshold(float a_level, const Curve& a_curve);

// the xp the level below a_level takes, or nullopt when a_threshold is not vanilla's for a_level, since another mod
// owns the curve then
std::optional<float> ThresholdBelow(float a_threshold, float a_level, const Curve& a_curve);
} // namespace DeathOfSkills::SkillProgress
