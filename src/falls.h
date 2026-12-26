#pragma once

#include "fall-tracker.h"

namespace DeathOfSkills::Falls
{
// reads fJumpFallHeightMin, which only exists once the game data has loaded
void Load();

// every frame, from the player's update
void Update(RE::PlayerCharacter* a_player, float a_delta);

// a long fall the setting lets through as a real death; asked off the main thread too
bool LetDie();

// where a long fall puts the player back, when the setting does
std::optional<Spot> SolidGround();

// just landed from a long fall, which is when it would hurt
bool Landed();

void MoveBack(RE::PlayerCharacter* a_player, const Spot& a_spot);

// false while the player has yet to reach the spot they are being moved to
bool Arrived();

// a loaded game starts with no fall and no ground known
void Forget();
} // namespace DeathOfSkills::Falls
