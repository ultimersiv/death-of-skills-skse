#pragma once

namespace DeathOfSkills::Forms
{
// Skyrim.esm spells, so the mod needs no plugin of its own; null if one is missing or another mod
// has turned it into something else
RE::SpellItem* Calm();
RE::SpellItem* Ethereal();

// the keyword the KID ini hands out; null when KID is not installed
RE::BGSKeyword* ResetKeyword();

// the location ref type that marks the boss of a dungeon or lair; null if it is missing
RE::BGSLocationRefType* BossRefType();

// ActorTypeDragon, which the dragon races carry; null if it is missing
RE::BGSKeyword* DragonKeyword();
} // namespace DeathOfSkills::Forms
