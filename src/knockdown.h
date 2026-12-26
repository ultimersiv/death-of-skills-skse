#pragma once

namespace DeathOfSkills::Knockdown
{
// knocks the player over limp; the game gets them up again by itself
void Begin(RE::PlayerCharacter* a_player);

// neither ragdolled nor still getting up
bool OnFeet(RE::PlayerCharacter* a_player);
} // namespace DeathOfSkills::Knockdown
