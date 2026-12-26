#pragma once

namespace DeathOfSkills::Magic
{
// a_caster casts on a_target at once; a zero magnitude keeps the spell's own
void Cast(RE::Actor* a_caster, RE::SpellItem* a_spell, RE::Actor* a_target, float a_magnitude = 0.0f,
          bool a_hideHitArt = false);

// leaves a_seconds to run on every effect a_spell has on a_target; false when it has none
bool SetRemaining(RE::Actor* a_target, RE::SpellItem* a_spell, float a_seconds);

void Dispel(RE::Actor* a_target, RE::SpellItem* a_spell);

bool Has(RE::Actor* a_target, RE::SpellItem* a_spell);
} // namespace DeathOfSkills::Magic
