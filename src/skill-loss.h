#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace DeathOfSkills::SkillLoss
{
// the vanilla skills, in actor value order from One-Handed to Enchanting
inline constexpr std::size_t kSkillCount{18};
inline constexpr std::int32_t kMaxPercent{100};
// a level lost leaves this much of the bar below, so the next death empties it before another level goes
inline constexpr float kBarAfterLevel{0.01f};

struct Settings
{
    std::int32_t percent{50}; // of a full bar, taken from each skill hit; zero turns the loss off
    std::int32_t count{3};    // the highest enabled skills that pay, times the streak; zero turns the loss off
    bool loseLevels{true};    // a skill hit with an empty bar loses a level
    std::int32_t floor{5};    // no skill drops below this level
};

struct Skill
{
    std::size_t index;
    float level;
    bool enabled;
    float xp{0.0f};        // progress toward the next level
    float threshold{0.0f}; // xp the next level takes
};

// how full the bar was and is, 1 for full
struct Change
{
    std::size_t index;
    float from;
    float to;              // at the level below when a level went
    bool levelLost{false}; // the bar was empty, so a level went
};

// how far a skill's bar is toward its next level, 1 for full
float Progress(const Skill& a_skill);

// the share of a full bar each skill hit loses, in percent, kept within 0 to kMaxPercent
std::int32_t Percent(const Settings& a_settings);

// each hit skill's bar before and after, in skill order: the a_settings.count highest with progress or a level to
// lose, times a_multiplier (the death streak's)
std::vector<Change> Compute(std::span<const Skill> a_skills, const Settings& a_settings, std::int32_t a_multiplier);
} // namespace DeathOfSkills::SkillLoss
