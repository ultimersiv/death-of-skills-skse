#include "magic.h"

#include "pch.h"

namespace
{
// VisitActiveEffects, since GetActiveEffectList is null on VR
bool ForEachEffect(RE::Actor* a_target, RE::SpellItem* a_spell, const std::function<void(RE::ActiveEffect*)>& a_apply)
{
    auto* magicTarget = a_target && a_spell ? a_target->AsMagicTarget() : nullptr;
    if (!magicTarget)
    {
        return false;
    }

    auto found = false;
    magicTarget->VisitActiveEffects(
        [&](RE::ActiveEffect* a_effect)
        {
            if (a_effect && a_effect->spell == a_spell)
            {
                found = true;
                a_apply(a_effect);
            }
            return RE::BSContainer::ForEachResult::kContinue;
        });
    return found;
}
} // namespace

void DeathOfSkills::Magic::Cast(RE::Actor* a_caster, RE::SpellItem* a_spell, RE::Actor* a_target, float a_magnitude,
                                bool a_hideHitArt)
{
    if (!a_caster || !a_spell || !a_target)
    {
        return;
    }

    auto* caster = a_caster->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant);
    if (!caster)
    {
        return;
    }

    caster->CastSpellImmediate(a_spell, a_hideHitArt, a_target, 1.0f, false, a_magnitude, nullptr);
}

bool DeathOfSkills::Magic::SetRemaining(RE::Actor* a_target, RE::SpellItem* a_spell, float a_seconds)
{
    return ForEachEffect(a_target, a_spell, [&](RE::ActiveEffect* a_effect)
                         { a_effect->duration = a_effect->elapsedSeconds + a_seconds; });
}

bool DeathOfSkills::Magic::Has(RE::Actor* a_target, RE::SpellItem* a_spell)
{
    return ForEachEffect(a_target, a_spell, [](RE::ActiveEffect*) {});
}

void DeathOfSkills::Magic::Dispel(RE::Actor* a_target, RE::SpellItem* a_spell)
{
    // collected first, since dispelling can unlink an effect from the list being walked
    std::vector<RE::ActiveEffect*> found;
    ForEachEffect(a_target, a_spell, [&](RE::ActiveEffect* a_effect) { found.push_back(a_effect); });
    for (auto* effect : found)
    {
        effect->Dispel(true);
    }
}
