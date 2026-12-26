#pragma once

#include "skill-loss.h"

namespace DeathOfSkills::Skills
{
// levels and progress of the vanilla skills, with the exclude toggles applied
std::vector<SkillLoss::Skill> Read(RE::PlayerCharacter* a_player);

// writes each skill's new progress toward its next level, and lowers the level of those whose bar was empty
void Apply(RE::PlayerCharacter* a_player, std::span<const SkillLoss::Change> a_changes);

// the in-game name, so a mod that renames a skill shows its own
const char* Name(std::size_t a_index);
} // namespace DeathOfSkills::Skills
