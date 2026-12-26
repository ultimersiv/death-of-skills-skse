#include "dragon-souls.h"

#include <algorithm>
#include <cmath>
#include <utility>

std::int32_t DeathOfSkills::DragonSouls::ToTake(float a_have, std::int32_t a_perDeath)
{
    // also false for NaN; another mod can leave the count below zero
    if (!(a_have >= 1.0f) || a_perDeath <= 0)
    {
        return 0;
    }
    return static_cast<std::int32_t>((std::min)(std::floor(a_have), static_cast<float>(a_perDeath)));
}

std::uint32_t DeathOfSkills::DragonSouls::Ledger::Add(std::uint32_t a_dragon, std::uint32_t a_souls)
{
    if (a_souls == 0)
    {
        return 0;
    }

    // a dragon that takes another soul is the newest again
    Held held{a_dragon, a_souls};
    if (const auto it = std::ranges::find(m_held, a_dragon, &Held::dragon); it != m_held.end())
    {
        held.souls += it->souls;
        m_held.erase(it);
    }
    m_held.push_back(held);

    if (m_held.size() <= kMaxHeld)
    {
        return 0;
    }
    const auto lost = m_held.front().souls;
    m_held.erase(m_held.begin());
    return lost;
}

std::uint32_t DeathOfSkills::DragonSouls::Ledger::Release(std::uint32_t a_dragon)
{
    const auto it = std::ranges::find(m_held, a_dragon, &Held::dragon);
    if (it == m_held.end())
    {
        return 0;
    }
    const auto souls = it->souls;
    m_held.erase(it);
    m_owed += souls;
    return souls;
}

std::uint32_t DeathOfSkills::DragonSouls::Ledger::TakeOwed()
{
    return std::exchange(m_owed, 0);
}

std::uint32_t DeathOfSkills::DragonSouls::Ledger::Total() const
{
    std::uint32_t total{0};
    for (const auto& held : m_held)
    {
        total += held.souls;
    }
    return total;
}

DeathOfSkills::DragonSouls::Saved DeathOfSkills::DragonSouls::Ledger::Contents() const
{
    return {m_owed, m_held};
}

void DeathOfSkills::DragonSouls::Ledger::Restore(Saved a_saved)
{
    m_owed = a_saved.owed;
    m_held.clear();
    for (const auto& held : a_saved.held)
    {
        Add(held.dragon, held.souls);
    }
}

std::vector<std::uint32_t> DeathOfSkills::DragonSouls::Encode(const Saved& a_saved)
{
    std::vector<std::uint32_t> data{a_saved.owed, static_cast<std::uint32_t>(a_saved.held.size())};
    for (const auto& held : a_saved.held)
    {
        data.push_back(held.dragon);
        data.push_back(held.souls);
    }
    return data;
}

std::optional<DeathOfSkills::DragonSouls::Saved> DeathOfSkills::DragonSouls::Decode(
    std::span<const std::uint32_t> a_data)
{
    if (a_data.size() < 2)
    {
        return std::nullopt;
    }
    const std::size_t count{a_data[1]};
    if (count > kMaxHeld || a_data.size() != 2 + 2 * count)
    {
        return std::nullopt;
    }

    Saved saved{a_data[0], {}};
    std::uint64_t souls{saved.owed};
    for (std::size_t i = 0; i < count; ++i)
    {
        saved.held.push_back({a_data[2 + 2 * i], a_data[3 + 2 * i]});
        souls += saved.held.back().souls;
    }
    if (souls > kMaxSouls)
    {
        return std::nullopt;
    }
    return saved;
}
