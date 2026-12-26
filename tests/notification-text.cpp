#include "notification-text.h"

#include <doctest/doctest.h>
#include <string>
#include <vector>

namespace
{
using namespace DeathOfSkills::NotificationText;

const DeathOfSkills::Translation::Table& English()
{
    return DeathOfSkills::Translation::Defaults();
}

std::string Message(const std::vector<Loss>& a_losses, std::uint32_t a_deaths = 1)
{
    return DeathMessage({a_losses, std::nullopt, std::nullopt, a_deaths}, English());
}
} // namespace

TEST_CASE("one skill is named")
{
    CHECK(Message({{"One-Handed", 50}}) == "One-Handed: -50%");
}

TEST_CASE("up to three skills are named, with one number for what they lost")
{
    CHECK(Message({{"One-Handed", 50}, {"Block", 50}}) == "One-Handed, Block: -50%");
    CHECK(Message({{"Hand to Hand", 50}, {"Security", 50}, {"Sneak", 50}}) == "Hand to Hand, Security, Sneak: -50%");
}

TEST_CASE("a skill with less in its bar does not change the number")
{
    CHECK(Message({{"Archery", 50}, {"Block", 20}}) == "Archery, Block: -50%");
}

TEST_CASE("many skills are counted, with the most any of them lost")
{
    CHECK(Message({{"A", 50}, {"B", 50}, {"C", 50}, {"D", 50}}) == "4 skills: -50%");
    CHECK(Message({{"A", 50}, {"B", 30}, {"C", 20}, {"D", 10}}) == "4 skills: -50%");
    CHECK(Message({{"A", 30}, {"B", 20}, {"C", 10}, {"D", 10}}) == "4 skills: -30%");
}

TEST_CASE("skills that lost a level get their own part, after the progress")
{
    CHECK(Message({{"Sneak", 0, true}}) == "Sneak: -1 level");
    CHECK(Message({{"One-Handed", 50}, {"Sneak", 0, true}, {"Block", 50}}) ==
          "One-Handed, Block: -50%. Sneak: -1 level");
    CHECK(Message({{"Sneak", 0, true}, {"Archery", 0, true}}, 2) == "Streak: 2. Sneak, Archery: -1 level");
}

TEST_CASE("past three skills in all, both parts are counted")
{
    CHECK(Message({{"A", 50}, {"B", 50}, {"C", 30}, {"D", 0, true}}) == "3 skills: -50%. 1 skill: -1 level");
    CHECK(Message({{"A", 0, true}, {"B", 0, true}, {"C", 0, true}, {"D", 0, true}}) == "4 skills: -1 level");
}

TEST_CASE("a level lost does not count toward the percent")
{
    CHECK(Message({{"Archery", 1}, {"Sneak", -1, true}}) == "Archery: -1%. Sneak: -1 level");
}

TEST_CASE("nothing to lose says so")
{
    CHECK(Message({}) == "No progress lost");
}

TEST_CASE("the streak shows only after the first death, at the front")
{
    CHECK(Message({{"Archery", 50}}).find("Streak") == std::string::npos);
    CHECK(Message({{"Archery", 50}}, 3) == "Streak: 3. Archery: -50%");
}

TEST_CASE("gold taken by an enemy names them")
{
    const std::vector<Loss> losses{{"Archery", 50}};
    CHECK(DeathMessage({losses, Gold{57, "Bandit Chief", "gold"}, std::nullopt, 1}, English()) ==
          "Archery: -50%. Bandit Chief took 57 gold");
}

TEST_CASE("coins take the plural past one, unless the name is gold or already plural")
{
    const std::vector<Loss> losses{{"Archery", 50}};
    const auto gold = [&](std::int32_t a_amount, std::string_view a_item)
    { return DeathMessage({losses, Gold{a_amount, "Bandit", a_item}, std::nullopt, 1}, English()); };
    CHECK(gold(57, "Septim") == "Archery: -50%. Bandit took 57 Septims");
    CHECK(gold(1, "Septim") == "Archery: -50%. Bandit took 1 Septim");
    CHECK(gold(57, "Septims") == "Archery: -50%. Bandit took 57 Septims");
    CHECK(gold(57, "Gold") == "Archery: -50%. Bandit took 57 Gold");
}

TEST_CASE("no gold lost says nothing about gold")
{
    const std::vector<Loss> losses{{"Archery", 50}};
    CHECK(DeathMessage({losses, Gold{0, "Bandit", "gold"}, std::nullopt, 1}, English()) == "Archery: -50%");
}

TEST_CASE("stress gives the rise, and stress already at the top is left out")
{
    const std::vector<Loss> losses{{"Archery", 50}};
    CHECK(DeathMessage({losses, std::nullopt, Stress{30.0f, 40.0f}, 1}, English()) == "Archery: -50%. Stress +10");
    CHECK(DeathMessage({losses, std::nullopt, Stress{99.8f, 100.0f}, 1}, English()) == "Archery: -50%");
}

TEST_CASE("the streak comes first, then skills, gold and stress")
{
    const std::vector<Loss> losses{{"Archery", 50}};
    CHECK(DeathMessage({losses, Gold{10, "Bandit", "Septim"}, Stress{30.0f, 40.0f}, 2}, English()) ==
          "Streak: 2. Archery: -50%. Bandit took 10 Septims. Stress +10");
}

TEST_CASE("a translation can reorder the message and use its own plural forms")
{
    using DeathOfSkills::Translation::Key;
    using DeathOfSkills::Translation::PluralRule;

    auto table = English();
    table.SetRule(PluralRule::kEastSlavic);
    table.Set(Key::kDeathSkillList, "-{n} %: {list}.");
    table.Set(Key::kDeathGoldItems, "{item}|{item}a|{item}ov");
    table.Set(Key::kDeathGoldTaken, "{amount} {item} zabral {taker}.");
    table.Set(Key::kDeathSentenceSeparator, "  ");

    const std::vector<Loss> losses{{"Archery", 50}, {"Block", 30}};
    CHECK(DeathMessage({losses, Gold{57, "Bandit", "Septim"}, std::nullopt, 1}, table) ==
          "-50 %: Archery, Block.  57 Septimov zabral Bandit.");
}

TEST_CASE("the count of skills takes the language's plural form")
{
    using DeathOfSkills::Translation::Key;
    using DeathOfSkills::Translation::PluralRule;

    auto table = English();
    table.SetRule(PluralRule::kEastSlavic);
    table.Set(Key::kDeathSkills, "{n} navyk|{n} navyka|{n} navykov");

    const std::vector<Loss> losses{{"A", 50}, {"B", 50}, {"C", 50}, {"D", 50}};
    CHECK(DeathMessage({losses, std::nullopt, std::nullopt, 1}, table) == "4 navyka: -50%");
}

TEST_CASE("a dragon that took the gold too is named once, for both")
{
    const std::vector<Loss> losses{{"Archery", 50}};
    CHECK(DeathMessage({losses, Gold{57, "Mirmulnir", "Septim"}, std::nullopt, 1, Souls{1, "Mirmulnir", true}},
                       English()) == "Archery: -50%. Mirmulnir took 57 Septims and a dragon soul");
    CHECK(DeathMessage({losses, Gold{57, "Mirmulnir", "Septim"}, std::nullopt, 1, Souls{2, "Mirmulnir", true}},
                       English()) == "Archery: -50%. Mirmulnir took 57 Septims and 2 dragon souls");
}

TEST_CASE("a dragon that took no gold has its own part, after the gold")
{
    const std::vector<Loss> losses{{"Archery", 50}};
    CHECK(DeathMessage({losses, std::nullopt, std::nullopt, 1, Souls{1, "Blood Dragon", true}}, English()) ==
          "Archery: -50%. Blood Dragon took a dragon soul");
    CHECK(DeathMessage({losses, Gold{57, "Bandit", "Septim"}, std::nullopt, 1, Souls{1, "Blood Dragon", false}},
                       English()) == "Archery: -50%. Bandit took 57 Septims. Blood Dragon took a dragon soul");
    CHECK(DeathMessage({losses, Gold{0, "Blood Dragon", "Septim"}, std::nullopt, 1, Souls{3, "Blood Dragon", true}},
                       English()) == "Archery: -50%. Blood Dragon took 3 dragon souls");
}

TEST_CASE("dragon souls come before stress, and none taken says nothing")
{
    const std::vector<Loss> losses{{"Archery", 50}};
    CHECK(DeathMessage({losses, std::nullopt, Stress{30.0f, 40.0f}, 2, Souls{1, "Dragon", false}}, English()) ==
          "Streak: 2. Archery: -50%. Dragon took a dragon soul. Stress +10");
    CHECK(DeathMessage({losses, std::nullopt, std::nullopt, 1, Souls{0, "Dragon", false}}, English()) ==
          "Archery: -50%");
}
