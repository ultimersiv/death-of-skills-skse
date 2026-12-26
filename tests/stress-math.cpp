#include "stress-math.h"

#include <doctest/doctest.h>

using DeathOfSkills::StressMath::Add;

TEST_CASE("stress goes up by the amount")
{
    CHECK(Add(20.0f, 10.0f) == 30.0f);
}

TEST_CASE("stress stops at 100, and stress Stress and Fear put past it is left alone")
{
    CHECK(Add(95.0f, 10.0f) == 100.0f);
    CHECK(Add(130.0f, 10.0f) == 130.0f);
}

TEST_CASE("stress below zero is brought back to the range")
{
    CHECK(Add(-5.0f, 3.0f) == 0.0f);
}
