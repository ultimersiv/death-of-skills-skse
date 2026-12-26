#pragma once

namespace DeathOfSkills::Enemies
{
// forgets who the player hit after the last death; call at each new one
void ForgetHits();

// a hit by the player; a real attack on an enemy leaves it free to fight back from now on
void OnPlayerHit(RE::TESObjectREFR* a_target, RE::FormID a_source, RE::FormID a_projectile);

// ends every fight with the player, wherever it is
void StopAllCombat(RE::PlayerCharacter* a_player);

// stops and calms whoever in range would fight; a_remaining is how long the calm has left to hold
void Sweep(RE::PlayerCharacter* a_player, float a_remaining);

// the nearest live enemy fighting the player near their body, who can be killed for the gold back; null if none
RE::NiPointer<RE::Actor> GoldTaker(RE::PlayerCharacter* a_player);

// carries ActorTypeDragon, on its race or its base
bool IsDragon(const RE::Actor* a_actor);

// a live dragon that killed the player as an enemy, and could be killed to win the soul back
bool TakesDragonSoul(RE::PlayerCharacter* a_player, RE::Actor* a_killer);

// stops what the last sweep held, every frame while the calm lasts: those the calm cannot touch swung again between
// sweeps
void Hold();

// health to a_percent, stamina and magicka to full
void RestoreEnemies(RE::PlayerCharacter* a_player, float a_healthPercent);
} // namespace DeathOfSkills::Enemies
