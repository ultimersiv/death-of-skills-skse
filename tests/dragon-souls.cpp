#include "dragon-souls.h"

#include <doctest/doctest.h>
#include <limits>
#include <vector>

using namespace DeathOfSkills::DragonSouls;

TEST_CASE("a dragon takes what the setting says, never more than the player has")
{
    CHECK(ToTake(5.0f, 1) == 1);
    CHECK(ToTake(5.0f, 3) == 3);
    CHECK(ToTake(2.0f, 3) == 2);
    CHECK(ToTake(0.0f, 1) == 0);
}

TEST_CASE("part of a soul, a count below zero or the setting at zero takes nothing")
{
    CHECK(ToTake(0.5f, 1) == 0);
    CHECK(ToTake(2.5f, 3) == 2);
    CHECK(ToTake(-1.0f, 1) == 0);
    CHECK(ToTake(std::numeric_limits<float>::quiet_NaN(), 1) == 0);
    CHECK(ToTake(5.0f, 0) == 0);
    CHECK(ToTake(5.0f, -1) == 0);
}

TEST_CASE("a dragon that dies owes back what it took")
{
    Ledger ledger;
    ledger.Add(0x100, 1);
    ledger.Add(0x200, 1);
    CHECK(ledger.Total() == 2);

    CHECK(ledger.Release(0x100) == 1);
    CHECK(ledger.Total() == 1);
    CHECK(ledger.Owed() == 1);

    CHECK(ledger.TakeOwed() == 1);
    CHECK(ledger.Owed() == 0);
    CHECK(ledger.TakeOwed() == 0);
}

TEST_CASE("a dragon that kills the player twice gives both souls back")
{
    Ledger ledger;
    ledger.Add(0x100, 1);
    ledger.Add(0x100, 1);
    CHECK(ledger.Total() == 2);
    CHECK(ledger.Contents().held.size() == 1);
    CHECK(ledger.Release(0x100) == 2);
}

TEST_CASE("the dying and the dead event give the souls back once")
{
    Ledger ledger;
    ledger.Add(0x100, 1);
    CHECK(ledger.Release(0x100) == 1);
    CHECK(ledger.Release(0x100) == 0);
    CHECK(ledger.Owed() == 1);
}

TEST_CASE("a dragon holding nothing owes nothing")
{
    Ledger ledger;
    CHECK(ledger.Release(0x100) == 0);
    CHECK(ledger.Add(0x100, 0) == 0);
    CHECK(ledger.Total() == 0);
    CHECK(ledger.Release(0x100) == 0);
}

TEST_CASE("past the limit the dragon that took a soul longest ago is forgotten")
{
    Ledger ledger;
    for (std::uint32_t i = 0; i < kMaxHeld; ++i)
    {
        CHECK(ledger.Add(0x1000 + i, 1) == 0);
    }
    // the first dragon takes another soul, so it is the newest again and the second one goes
    CHECK(ledger.Add(0x1000, 1) == 0);
    CHECK(ledger.Add(0x9000, 1) == 1);
    CHECK(ledger.Contents().held.size() == kMaxHeld);
    CHECK(ledger.Release(0x1001) == 0);
    CHECK(ledger.Release(0x1000) == 2);
}

TEST_CASE("the co-save keeps the dragons and the souls owed")
{
    Ledger ledger;
    ledger.Add(0x100, 1);
    ledger.Add(0xFF000ABC, 2);
    ledger.Add(0x300, 1);
    ledger.Release(0x300);

    const auto data = Encode(ledger.Contents());
    CHECK(data == std::vector<std::uint32_t>{1, 2, 0x100, 1, 0xFF000ABC, 2});

    const auto saved = Decode(data);
    REQUIRE(saved.has_value());
    Ledger loaded;
    loaded.Restore(*saved);
    CHECK(loaded.Owed() == 1);
    CHECK(loaded.Total() == 3);
    CHECK(loaded.Release(0xFF000ABC) == 2);
}

TEST_CASE("the fullest ledger fits the longest record the co-save reads")
{
    Ledger ledger;
    for (std::uint32_t i = 0; i < kMaxHeld; ++i)
    {
        ledger.Add(0x1000 + i, 1);
    }
    const auto data = Encode(ledger.Contents());
    CHECK(data.size() == kMaxWords);
    CHECK(Decode(data).has_value());
}

TEST_CASE("a record that is not a ledger is refused")
{
    CHECK_FALSE(Decode(std::vector<std::uint32_t>{}).has_value());
    CHECK_FALSE(Decode(std::vector<std::uint32_t>{0}).has_value());
    CHECK_FALSE(Decode(std::vector<std::uint32_t>{0, 1, 0x100}).has_value());
    CHECK_FALSE(Decode(std::vector<std::uint32_t>{0, 2, 0x100, 1}).has_value());
    CHECK_FALSE(Decode(std::vector<std::uint32_t>{0, kMaxHeld + 1}).has_value());
    CHECK(Decode(std::vector<std::uint32_t>{3, 0}).has_value());
    CHECK_FALSE(Decode(std::vector<std::uint32_t>{0x80000000, 0}).has_value());
    CHECK_FALSE(Decode(std::vector<std::uint32_t>{0, 1, 0x100, kMaxSouls + 1}).has_value());
    CHECK(Decode(std::vector<std::uint32_t>{0, 1, 0x100, kMaxSouls}).has_value());
}

TEST_CASE("loading keeps the newest dragons and skips those holding nothing")
{
    Saved saved;
    for (std::uint32_t i = 0; i < kMaxHeld + 2; ++i)
    {
        saved.held.push_back({0x1000 + i, 1});
    }
    saved.held.push_back({0x5000, 0});

    Ledger ledger;
    ledger.Restore(saved);
    const auto held = ledger.Contents().held;
    CHECK(held.size() == kMaxHeld);
    CHECK(held.front().dragon == 0x1002);
    CHECK(ledger.Release(0x5000) == 0);
}
