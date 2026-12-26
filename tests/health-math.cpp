#include "health-math.h"

#include <doctest/doctest.h>

using DeathOfSkills::HealthMath::RestoreAmount;

TEST_CASE("full restore tops health up to the maximum")
{
    CHECK(RestoreAmount(1.0f, 250.0f, 100.0f) == doctest::Approx(249.0f));
}

TEST_CASE("a partial restore ends at that share of the maximum")
{
    CHECK(RestoreAmount(1.0f, 200.0f, 50.0f) == doctest::Approx(99.0f));
}

TEST_CASE("health already above the target is not taken away")
{
    CHECK(RestoreAmount(180.0f, 200.0f, 50.0f) == 0.0f);
}

TEST_CASE("zero percent restores nothing")
{
    CHECK(RestoreAmount(0.0f, 200.0f, 0.0f) == 0.0f);
}

TEST_CASE("negative health is brought back up to the target")
{
    CHECK(RestoreAmount(-30.0f, 100.0f, 100.0f) == doctest::Approx(130.0f));
}

TEST_CASE("percent outside 0 to 100 is clamped")
{
    CHECK(RestoreAmount(0.0f, 100.0f, 150.0f) == doctest::Approx(100.0f));
    CHECK(RestoreAmount(0.0f, 100.0f, -10.0f) == 0.0f);
}
