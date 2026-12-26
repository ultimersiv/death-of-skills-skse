#include "skills.h"

#include "pch.h"

#include "config.h"
#include "skill-progress.h"

namespace
{
using DeathOfSkills::SkillLoss::kSkillCount;

constexpr std::array<const char*, kSkillCount> kFallbackNames{
    "One-Handed",  "Two-Handed",  "Archery",     "Block",    "Smithing",    "Heavy Armor",
    "Light Armor", "Pickpocket",  "Lockpicking", "Sneak",    "Alchemy",     "Speech",
    "Alteration",  "Conjuration", "Destruction", "Illusion", "Restoration", "Enchanting",
};

RE::ActorValue ToActorValue(std::size_t a_index)
{
    return static_cast<RE::ActorValue>(std::to_underlying(RE::ActorValue::kOneHanded) + a_index);
}

// the progress bars, in actor value order; null when the game has none yet
RE::PlayerCharacter::PlayerSkills::Data* BarsOf(RE::PlayerCharacter* a_player)
{
    // VR keeps the player's data elsewhere, and the SE/AE accessor asserts there
    auto* vr     = a_player ? a_player->GetVRInfoRuntimeData() : nullptr;
    auto* skills = vr ? vr->skills : a_player ? a_player->GetInfoRuntimeData().skills : nullptr;
    return skills ? skills->data : nullptr;
}

std::optional<DeathOfSkills::SkillProgress::Curve> CurveOf(RE::ActorValue a_value)
{
    const auto* info = RE::ActorValueList::GetActorValueInfo(a_value);
    if (!info || !info->skill)
    {
        return std::nullopt;
    }

    auto* settings = RE::GameSettingCollection::GetSingleton();
    auto* exponent = settings ? settings->GetSetting("fSkillUseCurve") : nullptr;
    if (!exponent)
    {
        return std::nullopt;
    }

    return DeathOfSkills::SkillProgress::Curve{info->skill->improveMult, info->skill->improveOffset,
                                               exponent->GetFloat()};
}

// otherwise the bar keeps the old level's threshold, and winning the level back costs more than it should
void LoseLevel(RE::ActorValueOwner* a_values, RE::PlayerCharacter::PlayerSkills::Data::SkillData& a_bar,
               const DeathOfSkills::SkillLoss::Change& a_change)
{
    const auto value = ToActorValue(a_change.index);
    const auto level = a_values->GetBaseActorValue(value);
    // checked before the level changes, in case the game works the threshold out again then
    const auto curve = CurveOf(value);
    const auto below =
        curve ? DeathOfSkills::SkillProgress::ThresholdBelow(a_bar.levelThreshold, level, *curve) : std::nullopt;
    a_values->SetBaseActorValue(value, level - 1.0f);
    if (below)
    {
        a_bar.levelThreshold = *below;
    }
    a_bar.xp = a_change.to * a_bar.levelThreshold;
    logs::info("{} level {:.0f} -> {:.0f}, progress {:.0f}% of {:.0f} xp ({})",
               DeathOfSkills::Skills::Name(a_change.index), level, level - 1.0f, a_change.to * 100.0f,
               a_bar.levelThreshold, below ? "vanilla curve" : "another curve, threshold kept");
}
} // namespace

std::vector<DeathOfSkills::SkillLoss::Skill> DeathOfSkills::Skills::Read(RE::PlayerCharacter* a_player)
{
    std::vector<SkillLoss::Skill> skills;
    auto* values = a_player ? a_player->AsActorValueOwner() : nullptr;
    if (!values)
    {
        return skills;
    }

    const auto* bars = BarsOf(a_player);
    for (std::size_t i = 0; i < kSkillCount; ++i)
    {
        SkillLoss::Skill skill{i, values->GetBaseActorValue(ToActorValue(i)), Config::skills[i].GetValue()};
        if (bars)
        {
            skill.xp        = bars->skills[i].xp;
            skill.threshold = bars->skills[i].levelThreshold;
        }
        skills.push_back(skill);
    }
    return skills;
}

void DeathOfSkills::Skills::Apply(RE::PlayerCharacter* a_player, std::span<const SkillLoss::Change> a_changes)
{
    auto* bars   = BarsOf(a_player);
    auto* values = a_player ? a_player->AsActorValueOwner() : nullptr;
    if (!bars || !values)
    {
        return;
    }

    for (const auto& change : a_changes)
    {
        if (change.index >= kSkillCount)
        {
            continue;
        }

        auto& bar = bars->skills[change.index];
        if (change.levelLost)
        {
            LoseLevel(values, bar, change);
            continue;
        }
        bar.xp = change.to * bar.levelThreshold;
        logs::info("{} progress {:.0f}% -> {:.0f}%", Name(change.index), change.from * 100.0f, change.to * 100.0f);
    }
}

const char* DeathOfSkills::Skills::Name(std::size_t a_index)
{
    if (a_index >= kSkillCount)
    {
        return "";
    }

    const auto* info = RE::ActorValueList::GetActorValueInfo(ToActorValue(a_index));
    const auto* name = info ? info->GetFullName() : nullptr;
    return name && *name ? name : kFallbackNames[a_index];
}
