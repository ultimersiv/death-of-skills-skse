#include "streak.h"

#include <doctest/doctest.h>

using DeathOfSkills::Streak::Multiplier;
using DeathOfSkills::Streak::SleepResets;

TEST_CASE("a full sleep resets and a short or interrupted one does not")
{
    CHECK(SleepResets(8.0f, false, 7.0f));
    CHECK(SleepResets(7.0f, false, 7.0f));
    CHECK(SleepResets(6.95f, false, 7.0f));
    CHECK_FALSE(SleepResets(5.0f, false, 7.0f));
    CHECK_FALSE(SleepResets(8.0f, true, 7.0f));
}

TEST_CASE("a zero minimum resets on any finished sleep")
{
    CHECK(SleepResets(0.0f, false, 0.0f));
}

TEST_CASE("the multiplier counts deaths up to its cap")
{
    CHECK(Multiplier(1, 5) == 1);
    CHECK(Multiplier(4, 5) == 4);
    CHECK(Multiplier(40, 5) == 5);
}

TEST_CASE("the multiplier is never below one")
{
    CHECK(Multiplier(0, 5) == 1);
    CHECK(Multiplier(4, 0) == 1);
}
