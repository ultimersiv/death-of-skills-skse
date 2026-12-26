#pragma once

namespace DeathOfSkills::Health
{
// brings health, stamina or magicka up to a_percent of its maximum, never down
void Restore(RE::Actor* a_actor, RE::ActorValue a_value, float a_percent);

void RestoreStaminaMagicka(RE::Actor* a_actor);
} // namespace DeathOfSkills::Health
