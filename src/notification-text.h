#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "translation.h"

namespace DeathOfSkills::NotificationText
{
// past this many skills the message gives a count instead of names, or it runs off the screen
inline constexpr std::size_t kMaxNamed{3};

struct Loss
{
    std::string_view name;
    float percent;         // of a full bar, lost; not read when a level went
    bool levelLost{false}; // the bar was empty, so a level went
};

struct Gold
{
    std::int32_t amount;
    std::string_view taker;
    std::string_view item;
};

struct Stress
{
    float before;
    float after;
};

struct Souls
{
    std::int32_t count;
    std::string_view dragon;
    bool tookGold{false}; // the dragon also took the gold, so one part names it for both
};

struct Death
{
    std::span<const Loss> losses;
    std::optional<Gold> gold;
    std::optional<Stress> stress;
    std::uint32_t deaths; // counts this one, since the streak last reset
    std::optional<Souls> souls{};
};

std::string DeathMessage(const Death& a_death, const Translation::Table& a_text);

// the coin named as a sentence uses it for a_amount of them: "Septims", "gold"
std::string ItemName(std::int32_t a_amount, std::string_view a_item, const Translation::Table& a_text);
} // namespace DeathOfSkills::NotificationText
