#include "skill-loss.h"

#include <doctest/doctest.h>
#include <vector>

namespace
{
using namespace DeathOfSkills::SkillLoss;

struct Bar
{
    float level;
    float progress;
};

// a threshold of 100 makes xp read as the percent of the bar
std::vector<Skill> Bars(std::initializer_list<Bar> a_bars)
{
    std::vector<Skill> skills;
    for (const auto& bar : a_bars)
    {
        skills.push_back({skills.size(), bar.level, true, bar.progress * 100.0f, 100.0f});
    }
    return skills;
}
} // namespace

TEST_CASE("each skill hit loses half a full bar by default")
{
    const auto changes = Compute(Bars({{50, 0.9f}, {40, 0.75f}, {30, 0.6f}}), Settings{}, 1);
    REQUIRE(changes.size() == 3);
    CHECK(changes[0].from == doctest::Approx(0.9f));
    CHECK(changes[0].to == doctest::Approx(0.4f));
    CHECK(changes[1].to == doctest::Approx(0.25f));
    CHECK(changes[2].to == doctest::Approx(0.1f));
}

TEST_CASE("a bar never goes below empty")
{
    const auto changes = Compute(Bars({{50, 0.3f}}), Settings{}, 1);
    REQUIRE(changes.size() == 1);
    CHECK(changes[0].from == doctest::Approx(0.3f));
    CHECK(changes[0].to == 0.0f);
}

TEST_CASE("two deaths empty any bar")
{
    auto skills       = Bars({{50, 0.9f}});
    const auto first  = Compute(skills, Settings{}, 1);
    skills[0].xp      = first[0].to * 100.0f;
    const auto second = Compute(skills, Settings{}, 1);
    REQUIRE(second.size() == 1);
    CHECK(second[0].to == 0.0f);
    skills[0].xp     = 0.0f;
    const auto third = Compute(skills, Settings{}, 1);
    REQUIRE(third.size() == 1);
    CHECK(third[0].levelLost);
}

TEST_CASE("the percent can be changed")
{
    Settings settings;
    settings.percent = 25;
    CHECK(Compute(Bars({{50, 0.8f}}), settings, 1)[0].to == doctest::Approx(0.55f));

    settings.percent = 100;
    CHECK(Compute(Bars({{50, 0.8f}}), settings, 1)[0].to == 0.0f);
}

TEST_CASE("with level loss off an empty bar is skipped and the next skill pays")
{
    Settings settings;
    settings.count      = 2;
    settings.loseLevels = false;
    const auto changes  = Compute(Bars({{90, 0.0f}, {70, 0.5f}, {60, 0.5f}, {20, 0.5f}}), settings, 1);
    REQUIRE(changes.size() == 2);
    CHECK(changes[0].index == 1);
    CHECK(changes[1].index == 2);
}

TEST_CASE("a skill with no threshold has no bar or level to lose")
{
    auto skills         = Bars({{50, 0.5f}, {40, 0.0f}});
    skills[0].threshold = 0.0f;
    skills[1].threshold = 0.0f;
    CHECK(Compute(skills, Settings{}, 1).empty());
}

TEST_CASE("a bar past its threshold loses the same amount")
{
    auto skills        = Bars({{50, 0.5f}});
    skills[0].xp       = 150.0f;
    const auto changes = Compute(skills, Settings{}, 1);
    REQUIRE(changes.size() == 1);
    CHECK(changes[0].from == doctest::Approx(1.5f));
    CHECK(changes[0].to == doctest::Approx(1.0f));
}

TEST_CASE("a bar under half a percent counts as empty")
{
    Settings settings;
    settings.count     = 1;
    const auto changes = Compute(Bars({{90, 0.004f}, {70, 0.5f}}), settings, 1);
    REQUIRE(changes.size() == 1);
    CHECK(changes[0].index == 0);
    CHECK(changes[0].levelLost);

    settings.loseLevels = false;
    CHECK(Compute(Bars({{90, 0.004f}, {70, 0.5f}}), settings, 1)[0].index == 1);
}

TEST_CASE("a leftover under half a percent is emptied")
{
    const auto changes = Compute(Bars({{50, 0.503f}}), Settings{}, 1);
    REQUIRE(changes.size() == 1);
    CHECK(changes[0].to == 0.0f);
}

TEST_CASE("excluded skills never lose progress")
{
    auto skills        = Bars({{50, 0.5f}, {40, 0.5f}});
    skills[0].enabled  = false;
    const auto changes = Compute(skills, Settings{}, 1);
    REQUIRE(changes.size() == 1);
    CHECK(changes[0].index == 1);
}

TEST_CASE("zero percent or zero skills costs nothing")
{
    Settings settings;
    settings.percent = 0;
    CHECK(Compute(Bars({{50, 0.5f}}), settings, 1).empty());

    settings       = Settings{};
    settings.count = 0;
    CHECK(Compute(Bars({{50, 0.5f}}), settings, 1).empty());
}

TEST_CASE("the highest skills are picked and reported in skill order")
{
    Settings settings;
    settings.count     = 2;
    const auto changes = Compute(Bars({{40, 0.5f}, {90, 0.5f}, {20, 0.5f}, {70, 0.5f}}), settings, 1);
    REQUIRE(changes.size() == 2);
    CHECK(changes[0].index == 1);
    CHECK(changes[1].index == 3);
}

TEST_CASE("ties go to skill order")
{
    Settings settings;
    settings.count     = 1;
    const auto changes = Compute(Bars({{60, 0.5f}, {60, 0.5f}, {60, 0.5f}}), settings, 1);
    REQUIRE(changes.size() == 1);
    CHECK(changes[0].index == 0);
}

TEST_CASE("by default the three highest skills pay")
{
    const auto changes = Compute(Bars({{40, 0.5f}, {90, 0.5f}, {20, 0.5f}, {70, 0.5f}, {60, 0.5f}}), Settings{}, 1);
    REQUIRE(changes.size() == 3);
    CHECK(changes[0].index == 1);
    CHECK(changes[1].index == 3);
    CHECK(changes[2].index == 4);
}

TEST_CASE("the streak hits more skills, each losing the same amount")
{
    const auto skills = Bars({{90, 0.9f},
                              {80, 0.9f},
                              {70, 0.9f},
                              {60, 0.9f},
                              {50, 0.9f},
                              {40, 0.9f},
                              {30, 0.9f},
                              {20, 0.9f},
                              {10, 0.9f},
                              {5, 0.9f}});
    CHECK(Compute(skills, Settings{}, 1).size() == 3);
    CHECK(Compute(skills, Settings{}, 2).size() == 6);
    CHECK(Compute(skills, Settings{}, 3).size() == 9);
    for (const auto& change : Compute(skills, Settings{}, 3))
    {
        CHECK(change.to == doctest::Approx(0.4f));
    }
}

TEST_CASE("a multiplier below one counts as one")
{
    CHECK(Compute(Bars({{50, 0.5f}, {40, 0.5f}, {30, 0.5f}, {20, 0.5f}}), Settings{}, 0).size() == 3);
}

TEST_CASE("a streak past the skills with something to lose takes them all")
{
    CHECK(Compute(Bars({{50, 0.5f}, {40, 0.0f}, {5, 0.0f}}), Settings{}, 5).size() == 2);
}

TEST_CASE("skills at 100 and past it from an uncapper lose progress like any other")
{
    const auto changes = Compute(Bars({{100, 0.8f}, {150, 0.6f}}), Settings{}, 1);
    REQUIRE(changes.size() == 2);
    CHECK(changes[0].to == doctest::Approx(0.3f));
    CHECK(changes[1].to == doctest::Approx(0.1f));
}

TEST_CASE("an empty bar loses a level and keeps a sliver of the bar below")
{
    const auto changes = Compute(Bars({{50, 0.0f}, {40, 0.5f}}), Settings{}, 1);
    REQUIRE(changes.size() == 2);
    CHECK(changes[0].levelLost);
    CHECK(changes[0].from == 0.0f);
    CHECK(changes[0].to == doctest::Approx(kBarAfterLevel));
    CHECK_FALSE(changes[1].levelLost);
}

TEST_CASE("after a level the next death empties the sliver, and the one after takes another level")
{
    auto skills = Bars({{49, kBarAfterLevel}});

    const auto second = Compute(skills, Settings{}, 1);
    REQUIRE(second.size() == 1);
    CHECK_FALSE(second[0].levelLost);
    CHECK(second[0].to == 0.0f);

    skills[0].xp     = 0.0f;
    const auto third = Compute(skills, Settings{}, 1);
    REQUIRE(third.size() == 1);
    CHECK(third[0].levelLost);
}

TEST_CASE("no skill drops below the lowest level, and one there with an empty bar is passed over")
{
    Settings settings;
    settings.count = 1;
    auto changes   = Compute(Bars({{6, 0.0f}, {5, 0.0f}}), settings, 1);
    REQUIRE(changes.size() == 1);
    CHECK(changes[0].index == 0);

    changes = Compute(Bars({{5, 0.0f}, {4, 0.5f}}), settings, 1);
    REQUIRE(changes.size() == 1);
    CHECK(changes[0].index == 1);
    CHECK_FALSE(changes[0].levelLost);

    settings.floor = 30;
    CHECK(Compute(Bars({{30, 0.0f}}), settings, 1).empty());
    CHECK(Compute(Bars({{31, 0.0f}}), settings, 1).size() == 1);

    settings.floor = 0;
    CHECK(Compute(Bars({{1, 0.0f}}), settings, 1).size() == 1);
    CHECK(Compute(Bars({{0, 0.0f}}), settings, 1).empty());
}

TEST_CASE("a skill at 100 with an empty bar loses a level like any other")
{
    const auto changes = Compute(Bars({{100, 0.0f}}), Settings{}, 1);
    REQUIRE(changes.size() == 1);
    CHECK(changes[0].levelLost);
}

TEST_CASE("with level loss off an empty bar never costs a level")
{
    Settings settings;
    settings.loseLevels = false;
    CHECK(Compute(Bars({{50, 0.0f}, {40, 0.0f}}), settings, 1).empty());
    for (const auto& change : Compute(Bars({{50, 0.3f}, {40, 0.9f}}), settings, 1))
    {
        CHECK_FALSE(change.levelLost);
    }
}

TEST_CASE("no skills means no changes")
{
    CHECK(Compute(std::vector<Skill>{}, Settings{}, 1).empty());
}
