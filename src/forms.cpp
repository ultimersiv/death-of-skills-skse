#include "forms.h"

#include "pch.h"

namespace
{
using Archetype = RE::EffectSetting::Archetype;
using SpellType = RE::MagicSystem::SpellType;

constexpr auto kSkyrim       = "Skyrim.esm";
constexpr auto kResetKeyword = "DeathOfSkills_ResetStreak";

// both self-delivered, so they land without a projectile that could miss
constexpr RE::FormID kCalmID{0x0EA291};     // DA08SelfPacify, not hostile
constexpr RE::FormID kEtherealID{0x05F6EB}; // VoiceBecomeEthereal1

constexpr RE::FormID kBossID{0x0130F7};     // Boss
constexpr RE::FormID kDragonID{0x035D59};   // ActorTypeDragon

// mods rework vanilla spells, even into permanent abilities, so each is checked for the shape it is used for
RE::SpellItem* Spell(RE::FormID a_id, std::string_view a_what, SpellType a_type, Archetype a_archetype)
{
    auto* spell = RE::TESDataHandler::GetSingleton()->LookupForm<RE::SpellItem>(a_id, kSkyrim);
    if (!spell)
    {
        logs::warn("{} spell {:06X} not found in {}; {} is off", a_what, a_id, kSkyrim, a_what);
        return nullptr;
    }

    const auto hasEffect = std::any_of(
        spell->effects.begin(), spell->effects.end(), [&](const RE::Effect* a_effect)
        { return a_effect && a_effect->baseEffect && a_effect->baseEffect->GetArchetype() == a_archetype; });
    if (spell->GetSpellType() != a_type || !hasEffect)
    {
        logs::warn("{} spell {:06X} has been changed by another mod into something else; {} is off", a_what, a_id,
                   a_what);
        return nullptr;
    }

    if (spell->effects.size() > 1)
    {
        logs::info("{} spell {:06X} carries {} effects, so another mod has added to it", a_what, a_id,
                   spell->effects.size());
    }
    return spell;
}

RE::BGSKeyword* FindKeyword()
{
    if (auto* keyword = RE::TESForm::LookupByEditorID<RE::BGSKeyword>(kResetKeyword))
    {
        return keyword;
    }

    // keywords KID creates may miss the editor ID map, so look through them all
    for (auto* keyword : RE::TESDataHandler::GetSingleton()->GetFormArray<RE::BGSKeyword>())
    {
        if (keyword && std::string_view{keyword->GetFormEditorID()} == kResetKeyword)
        {
            return keyword;
        }
    }

    logs::info("{} not found; cure disease effects reset the streak instead", kResetKeyword);
    return nullptr;
}
} // namespace

RE::SpellItem* DeathOfSkills::Forms::Calm()
{
    static auto* spell = Spell(kCalmID, "calm", SpellType::kSpell, Archetype::kCalm);
    return spell;
}

RE::SpellItem* DeathOfSkills::Forms::Ethereal()
{
    static auto* spell = Spell(kEtherealID, "ethereal", SpellType::kVoicePower, Archetype::kEtherealize);
    return spell;
}

RE::BGSKeyword* DeathOfSkills::Forms::ResetKeyword()
{
    // looked up on first use in game, when KID has long finished
    static auto* keyword = FindKeyword();
    return keyword;
}

RE::BGSLocationRefType* DeathOfSkills::Forms::BossRefType()
{
    static auto* type = []
    {
        auto* found = RE::TESDataHandler::GetSingleton()->LookupForm<RE::BGSLocationRefType>(kBossID, kSkyrim);
        if (!found)
        {
            logs::warn("boss location ref type {:06X} not found in {}; bosses heal like any enemy", kBossID, kSkyrim);
        }
        return found;
    }();
    return type;
}

RE::BGSKeyword* DeathOfSkills::Forms::DragonKeyword()
{
    static auto* keyword = []
    {
        auto* found = RE::TESDataHandler::GetSingleton()->LookupForm<RE::BGSKeyword>(kDragonID, kSkyrim);
        if (!found)
        {
            logs::warn("dragon keyword {:06X} not found in {}; dragons heal like any enemy and take no souls",
                       kDragonID, kSkyrim);
        }
        return found;
    }();
    return keyword;
}
