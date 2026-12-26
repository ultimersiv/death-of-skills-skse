#include "notification-text.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <vector>

namespace
{
using namespace DeathOfSkills::NotificationText;
using DeathOfSkills::Translation::Key;
using DeathOfSkills::Translation::Table;

// the names joined, or how many there are when more skills paid than fit on the screen
std::string Names(std::span<const std::string_view> a_names, bool a_named, const Table& a_text)
{
    if (!a_named)
    {
        return a_text.Plural(Key::kDeathSkills, static_cast<double>(a_names.size()));
    }

    std::string list;
    for (const auto name : a_names)
    {
        if (!list.empty())
        {
            list += a_text.Get(Key::kDeathListSeparator);
        }
        list += name;
    }
    return list;
}

void AddSkillParts(std::vector<std::string>& a_parts, std::span<const Loss> a_losses, const Table& a_text)
{
    if (a_losses.empty())
    {
        a_parts.emplace_back(a_text.Get(Key::kDeathNoSkillLost));
        return;
    }

    std::vector<std::string_view> progressLost;
    std::vector<std::string_view> levelLost;
    // one number for all of them, so a skill with less in its bar shows more than it lost
    long long most{0};
    for (const auto& loss : a_losses)
    {
        if (loss.levelLost)
        {
            levelLost.push_back(loss.name);
            continue;
        }
        progressLost.push_back(loss.name);
        most = (std::max)(most, std::llround(loss.percent));
    }

    const auto named = a_losses.size() <= kMaxNamed;
    if (!progressLost.empty())
    {
        a_parts.push_back(a_text.Fill(Key::kDeathSkillList,
                                      {{"list", Names(progressLost, named, a_text)}, {"n", std::to_string(most)}}));
    }
    if (!levelLost.empty())
    {
        a_parts.push_back(a_text.Fill(Key::kDeathLevelList, {{"list", Names(levelLost, named, a_text)}}));
    }
}

bool SameIgnoringCase(std::string_view a_left, std::string_view a_right)
{
    return std::ranges::equal(
        a_left, a_right, [](char a_l, char a_r)
        { return std::tolower(static_cast<unsigned char>(a_l)) == std::tolower(static_cast<unsigned char>(a_r)); });
}

// gold has no plural
std::string GoldItem(const Gold& a_gold, const Table& a_text)
{
    const std::string item{a_gold.item};
    if (SameIgnoringCase(item, a_text.Get(Key::kDeathGoldName)))
    {
        return item;
    }

    const auto plural = a_text.Plural(Key::kDeathGoldItems, static_cast<double>(a_gold.amount), {{"item", item}});
    if (!plural.starts_with(item))
    {
        return plural;
    }
    // "Septims" already ends the way its plural would
    const auto ending = std::string_view{plural}.substr(item.size());
    return item.ends_with(ending) ? item : plural;
}

// a_souls when the dragon that took them also took the gold, so it is named once
std::string GoldPart(const Gold& a_gold, const Souls* a_souls, const Table& a_text)
{
    const auto amount = std::to_string(a_gold.amount);
    const auto item   = GoldItem(a_gold, a_text);
    if (a_souls)
    {
        return a_text.Plural(Key::kDeathGoldAndSouls, static_cast<double>(a_souls->count),
                             {{"taker", a_gold.taker}, {"amount", amount}, {"item", item}});
    }
    return a_text.Fill(Key::kDeathGoldTaken, {{"taker", a_gold.taker}, {"amount", amount}, {"item", item}});
}
} // namespace

std::string DeathOfSkills::NotificationText::DeathMessage(const Death& a_death, const Table& a_text)
{
    std::vector<std::string> parts;
    if (a_death.deaths > 1)
    {
        parts.push_back(a_text.Fill(Key::kDeathStreak, {{"n", std::to_string(a_death.deaths)}}));
    }
    AddSkillParts(parts, a_death.losses, a_text);

    const auto* gold    = a_death.gold && a_death.gold->amount > 0 ? &*a_death.gold : nullptr;
    const auto* souls   = a_death.souls && a_death.souls->count > 0 ? &*a_death.souls : nullptr;
    const auto together = gold && souls && souls->tookGold;
    if (gold)
    {
        parts.push_back(GoldPart(*gold, together ? souls : nullptr, a_text));
    }
    if (souls && !together)
    {
        parts.push_back(
            a_text.Plural(Key::kDeathDragonSouls, static_cast<double>(souls->count), {{"dragon", souls->dragon}}));
    }
    if (a_death.stress)
    {
        const auto rise = std::llround(a_death.stress->after) - std::llround(a_death.stress->before);
        if (rise > 0)
        {
            parts.push_back(a_text.Fill(Key::kDeathStress, {{"n", std::to_string(rise)}}));
        }
    }

    std::string text;
    for (const auto& part : parts)
    {
        if (!text.empty())
        {
            text += a_text.Get(Key::kDeathSentenceSeparator);
        }
        text += part;
    }
    return text;
}

std::string DeathOfSkills::NotificationText::ItemName(std::int32_t a_amount, std::string_view a_item,
                                                      const Table& a_text)
{
    return GoldItem({a_amount, {}, a_item}, a_text);
}
