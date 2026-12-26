#pragma once

#include "dragon-souls.h"

namespace DeathOfSkills::Dragons
{
// a_dragon killed the player and qualified at the blow (Enemies::TakesDragonSoul); it takes up to a_perDeath dragon
// souls if it still lives, and returns how many
std::int32_t TakeSouls(RE::PlayerCharacter* a_player, RE::Actor* a_dragon, std::int32_t a_perDeath);

// any actor dying: a dragon that holds souls owes them back; may be called off the main thread
void OnDeath(const RE::TESObjectREFR* a_dying);

// hands the player the souls owed by dragons that died, and returns how many; main thread only
std::int32_t ReturnOwed(RE::PlayerCharacter* a_player);

// for the co-save
DragonSouls::Saved Contents();
void Restore(DragonSouls::Saved a_saved);
} // namespace DeathOfSkills::Dragons
