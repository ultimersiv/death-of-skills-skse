#pragma once

namespace DeathOfSkills::Gold
{
struct Taken
{
    std::int32_t amount;
    std::string taker;
    std::string item; // the game's name for gold
};

// hands a_percent of the gold carried, times a_multiplier, to a_taker
std::optional<Taken> Take(RE::PlayerCharacter* a_player, RE::Actor& a_taker, float a_percent,
                          std::int32_t a_multiplier);
} // namespace DeathOfSkills::Gold
