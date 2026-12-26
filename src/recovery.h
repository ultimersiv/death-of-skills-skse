#pragma once

#include "quiz.h"

namespace DeathOfSkills::Recovery
{
// safe from any thread; the work is queued for the main thread. a_killer landed the blow, 0 for a fall or a trap
void OnPreventedDeath(RE::FormID a_killer);

// main thread, every frame
void Tick(RE::PlayerCharacter* a_player, float a_delta);

// anything still running belongs to the game that was left
void OnGameLoaded();

std::uint32_t StreakDeaths();
void SetStreakDeaths(std::uint32_t a_deaths);
std::uint32_t StreakSleeps();
void SetStreakSleeps(std::uint32_t a_sleeps);
// a sleep long enough to count; [Streak] iSleeps of them end the streak
void OnFullSleep();
// a_reason is only for the log
void ResetStreak(std::string_view a_reason);

// whether this character has had the first death explained, kept in the co-save
bool FirstDeathExplained();
void SetFirstDeathExplained(bool a_explained);

// who brought this character back, -1 before they chose; kept in the co-save, and the menu reads and sets it
std::int32_t Patron();
void SetPatron(std::int32_t a_patron);
// a game was started or loaded this session, so there is a character to have a patron
bool InGame();

// this character's place in every pile of questions, kept in the co-save; main thread
const Quiz::State& QuizState();
void SetQuizState(const Quiz::State& a_state);
} // namespace DeathOfSkills::Recovery
