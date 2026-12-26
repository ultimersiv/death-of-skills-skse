#include "skill-progress.h"

#include <doctest/doctest.h>

namespace
{
using namespace DeathOfSkills::SkillProgress;

// Lockpicking's values, which UESP works through as an example
constexpr Curve kLockpicking{0.25f, 300.0f, 1.95f};
} // namespace

TEST_CASE("threshold matches the vanilla formula")
{
    CHECK(Threshold(15.0f, kLockpicking) == doctest::Approx(349.13f).epsilon(0.001));
}

TEST_CASE("the level below takes vanilla's threshold for that level")
{
    const auto below = ThresholdBelow(Threshold(50.0f, kLockpicking), 50.0f, kLockpicking);
    REQUIRE(below.has_value());
    CHECK(*below == doctest::Approx(Threshold(49.0f, kLockpicking)));
    CHECK(*below < Threshold(50.0f, kLockpicking));
}

TEST_CASE("a threshold another mod changed is not vanilla's")
{
    CHECK_FALSE(ThresholdBelow(Threshold(50.0f, kLockpicking) * 2.0f, 50.0f, kLockpicking).has_value());
}

TEST_CASE("small rounding in the stored threshold still counts as vanilla")
{
    CHECK(ThresholdBelow(Threshold(50.0f, kLockpicking) * 1.005f, 50.0f, kLockpicking).has_value());
}

TEST_CASE("an empty threshold has no level below")
{
    CHECK_FALSE(ThresholdBelow(0.0f, 50.0f, kLockpicking).has_value());
}
