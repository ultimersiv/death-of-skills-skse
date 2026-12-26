#pragma once

namespace DeathOfSkills::StressAndFear
{
struct Change
{
    float before;
    float after;
};

// finds Stress and Fear's globals; call at kDataLoaded
void Load();
bool Installed();

// nullopt when nothing was added: Stress and Fear missing, or switched off in its own menu
std::optional<Change> AddStress(float a_amount);
} // namespace DeathOfSkills::StressAndFear
