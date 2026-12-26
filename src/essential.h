#pragma once

#include "translation.h"

namespace DeathOfSkills::Essential
{
// every frame, from the player's update
void Update(RE::PlayerCharacter* a_player);

// the game or a mod has made the player essential, so it ends a death in its own bleedout; asked off the main thread
bool LeftToGame();

// essential through its base form or a quest alias, not the actor's own flag, which Death Defiance System hooks
bool Flagged(const RE::Actor* a_actor);

// copied out of the forms, so the menu can hold it
struct Cause
{
    bool base{false};  // SetEssential on the player, not a quest alias
    std::string alias;
    std::string quest; // editor ID, or the form ID when it has none
};

// what made the player essential, for the menu; empty when nothing did
std::optional<Cause> Reason();

// the cause in words: a_text is Translation::Defaults() for the log, which stays English
std::string Describe(const Cause& a_cause, const Translation::Table& a_text);
} // namespace DeathOfSkills::Essential
