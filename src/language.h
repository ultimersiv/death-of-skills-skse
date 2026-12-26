#pragma once

#include "lore.h"
#include "quiz.h"
#include "translation.h"

namespace DeathOfSkills::Language
{
// reads the translation and lore files for the game's language; once, at kDataLoaded, when its ini has been read
void Load();

// English until Load has run; safe from any thread, the menu reads it from the render thread
const Translation::Table& Text();

// the pools the death stories are told from; empty until Load has run
const Lore::File& Lore();

// the patrons' questions; empty until Load has run
const Quiz::Decks& Quiz();
} // namespace DeathOfSkills::Language
