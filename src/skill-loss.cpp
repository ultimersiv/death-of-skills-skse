#include "skill-loss.h"

#include <algorithm>

namespace
{
using namespace DeathOfSkills::SkillLoss;

// under half a percent the message would say -0%, so such a bar counts as empty
constexpr float kEmpty{0.005f};

bool HasProgress(const Skill& a_skill)
{
    return Progress(a_skill) >= kEmpty;
}

// without a threshold there is no bar to set at the level below
bool CanLoseLevel(const Skill& a_skill, const Settings& a_settings)
{
    return a_settings.loseLevels && a_skill.threshold > 0.0f &&
           a_skill.level - 1.0f >= static_cast<float>((std::max)(a_settings.floor, 0));
}
} // namespace

float DeathOfSkills::SkillLoss::Progress(const Skill& a_skill)
{
    return a_skill.threshold > 0.0f ? (std::max)(a_skill.xp / a_skill.threshold, 0.0f) : 0.0f;
}

std::int32_t DeathOfSkills::SkillLoss::Percent(const Settings& a_settings)
{
    return std::clamp(a_settings.percent, 0, kMaxPercent);
}

std::vector<DeathOfSkills::SkillLoss::Change> DeathOfSkills::SkillLoss::Compute(std::span<const Skill> a_skills,
                                                                                const Settings& a_settings,
                                                                                std::int32_t a_multiplier)
{
    const auto percent = Percent(a_settings);
    if (percent <= 0 || a_settings.count <= 0)
    {
        return {};
    }

    // a skill with nothing to lose does not use up a highest-skill slot
    std::vector<Skill> candidates;
    for (const auto& skill : a_skills)
    {
        if (skill.enabled && (HasProgress(skill) || CanLoseLevel(skill, a_settings)))
        {
            candidates.push_back(skill);
        }
    }

    // a streak hits more skills rather than the same ones harder, since a bar soon runs empty
    const auto count =
        static_cast<std::size_t>(a_settings.count) * static_cast<std::size_t>((std::max)(a_multiplier, 1));
    if (candidates.size() > count)
    {
        std::ranges::stable_sort(candidates, [](const Skill& a_left, const Skill& a_right)
                                 { return a_left.level > a_right.level; });
        candidates.resize(count);
    }

    const auto loss = static_cast<float>(percent) / 100.0f;

    std::vector<Change> changes;
    for (const auto& skill : candidates)
    {
        const auto from = Progress(skill);
        if (!HasProgress(skill))
        {
            changes.push_back({skill.index, from, kBarAfterLevel, true});
            continue;
        }
        const auto to = from - loss;
        changes.push_back({skill.index, from, to < kEmpty ? 0.0f : to});
    }

    std::ranges::sort(changes, {}, &Change::index);
    return changes;
}
