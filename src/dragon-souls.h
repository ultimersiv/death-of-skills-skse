#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace DeathOfSkills::DragonSouls
{
// past this many dragons the one that took a soul longest ago is forgotten, its souls lost, so dragons that flew off
// and were never seen again do not pile up
inline constexpr std::size_t kMaxHeld{64};
// more souls than any game could gather, so a record past it is damaged
inline constexpr std::uint32_t kMaxSouls{100000};
// the longest record Encode writes, so a longer one is damaged and never read into memory
inline constexpr std::size_t kMaxWords{2 + 2 * kMaxHeld};

struct Held
{
    std::uint32_t dragon; // its form ID
    std::uint32_t souls;
};

// what the co-save keeps
struct Saved
{
    std::uint32_t owed{0};
    std::vector<Held> held;
};

// souls a death to a dragon takes: a_perDeath, never more than the player has
std::int32_t ToTake(float a_have, std::int32_t a_perDeath);

// which dragons hold the player's souls, and the souls owed back by those that died
class Ledger
{
  public:
    // returns the souls lost when the dragon that took one longest ago is forgotten to make room, else zero
    std::uint32_t Add(std::uint32_t a_dragon, std::uint32_t a_souls);

    // the dragon died, so its souls are owed back; returns how many, zero when it held none
    std::uint32_t Release(std::uint32_t a_dragon);

    // the souls owed back, which are then no longer owed
    std::uint32_t TakeOwed();

    std::uint32_t Owed() const { return m_owed; }
    // souls held by dragons still alive
    std::uint32_t Total() const;

    Saved Contents() const;
    // keeps the newest kMaxHeld, and skips dragons holding nothing
    void Restore(Saved a_saved);

  private:
    std::vector<Held> m_held; // the dragon that took a soul longest ago first
    std::uint32_t m_owed{0};
};

// owed, the count of dragons, then each dragon's form ID and souls
std::vector<std::uint32_t> Encode(const Saved& a_saved);

// nullopt when a_data is not something Encode wrote
std::optional<Saved> Decode(std::span<const std::uint32_t> a_data);
} // namespace DeathOfSkills::DragonSouls
