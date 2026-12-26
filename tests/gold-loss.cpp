#include "gold-loss.h"

#include <doctest/doctest.h>

using DeathOfSkills::GoldLoss::Amount;

TEST_CASE("a death costs a share of the gold carried")
{
    CHECK(Amount(1000, 5.0f, 1) == 50);
    CHECK(Amount(1234, 5.0f, 1) == 62);
}

TEST_CASE("each death in a streak costs five percent more")
{
    CHECK(Amount(1000, 5.0f, 2) == 100);
    CHECK(Amount(1000, 5.0f, 3) == 150);
}

TEST_CASE("nobody loses more than they carry")
{
    CHECK(Amount(1000, 50.0f, 5) == 1000);
    CHECK(Amount(0, 5.0f, 1) == 0);
}

TEST_CASE("a little gold can round down to nothing")
{
    CHECK(Amount(9, 5.0f, 1) == 0);
    CHECK(Amount(10, 5.0f, 1) == 1);
}

TEST_CASE("a zero share costs nothing")
{
    CHECK(Amount(1000, 0.0f, 3) == 0);
}
