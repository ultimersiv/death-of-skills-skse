#include "recovery-timeline.h"

#include <doctest/doctest.h>

namespace
{
using namespace DeathOfSkills::Recovery;

constexpr Timings kTimings{5.0f, 10.0f, 30.0f};

// steps a frame at a time, counting what came due
struct Run
{
    explicit Run(const Timings& a_timings) { timeline.Start(a_timings); }

    void For(float a_seconds, float a_frame = 0.1f)
    {
        for (float t = 0.0f; t < a_seconds - 1e-4f; t += a_frame)
        {
            const auto actions = timeline.Advance(a_frame);
            standUps += actions.standUp ? 1 : 0;
            sweeps += actions.sweep ? 1 : 0;
            finishes += actions.finished ? 1 : 0;
        }
    }

    Timeline timeline;
    int standUps{0};
    int sweeps{0};
    int finishes{0};
};
} // namespace

TEST_CASE("a new timeline is idle")
{
    const Timeline timeline;
    CHECK_FALSE(timeline.Active());
    CHECK_FALSE(timeline.Down());
    CHECK_FALSE(timeline.Protected());
    CHECK(timeline.PacifyRemaining() == 0.0f);
}

TEST_CASE("the player stands up once the down time has passed")
{
    Run run{kTimings};
    CHECK(run.timeline.Down());
    run.For(4.9f);
    CHECK(run.standUps == 0);
    run.For(0.2f);
    CHECK(run.standUps == 1);
    CHECK_FALSE(run.timeline.Down());
    run.For(10.0f);
    CHECK(run.standUps == 1);
}

TEST_CASE("getting up is noticed once the knock has had time to land")
{
    Run run{kTimings};
    run.For(0.3f);
    CHECK_FALSE(run.timeline.StandUpIfOnFeet(true));
    run.For(1.0f);
    CHECK_FALSE(run.timeline.StandUpIfOnFeet(false));
    CHECK(run.timeline.StandUpIfOnFeet(true));
    CHECK_FALSE(run.timeline.Down());
    CHECK_FALSE(run.timeline.StandUpIfOnFeet(true));
}

TEST_CASE("standing up early leaves no timed stand up to come")
{
    Run run{kTimings};
    run.For(2.0f);
    REQUIRE(run.timeline.StandUpIfOnFeet(true));
    run.For(10.0f);
    CHECK(run.standUps == 0);
}

TEST_CASE("getting up early ends the run once nothing else is left")
{
    Run run{{kDownTimeout, 0.0f, 0.0f}};
    run.For(1.0f);
    REQUIRE(run.timeline.StandUpIfOnFeet(true));
    run.For(0.1f);
    CHECK(run.finishes == 1);
    CHECK_FALSE(run.timeline.Active());
}

TEST_CASE("a stopped run notices no one getting up")
{
    Run run{kTimings};
    run.For(1.0f);
    run.timeline.Stop();
    CHECK_FALSE(run.timeline.StandUpIfOnFeet(true));
}

TEST_CASE("no down time means nobody has to stand up")
{
    Run run{{0.0f, 10.0f, 30.0f}};
    CHECK_FALSE(run.timeline.Down());
    CHECK_FALSE(run.timeline.StandUpIfOnFeet(true));
    run.For(31.0f);
    CHECK(run.standUps == 0);
}

TEST_CASE("protection counts down")
{
    Run run{kTimings};
    run.For(4.0f);
    CHECK(run.timeline.ProtectRemaining() == doctest::Approx(6.0f));
    run.For(10.0f);
    CHECK(run.timeline.ProtectRemaining() == 0.0f);
}

TEST_CASE("protection lasts its own length")
{
    Run run{kTimings};
    CHECK(run.timeline.Protected());
    run.For(9.9f);
    CHECK(run.timeline.Protected());
    run.For(0.2f);
    CHECK_FALSE(run.timeline.Protected());
    CHECK(run.timeline.Active());
}

TEST_CASE("sweeps come every half second while pacifying and then stop")
{
    // quarter-second frames add up exactly, so the count is exact too
    Run run{kTimings};
    run.For(30.0f, 0.25f);
    CHECK(run.sweeps == 59);
    run.For(5.0f, 0.25f);
    CHECK(run.sweeps == 59);
}

TEST_CASE("a long frame earns a single sweep")
{
    Timeline timeline;
    timeline.Start(kTimings);
    CHECK(timeline.Advance(3.0f).sweep);
    CHECK_FALSE(timeline.Advance(0.1f).sweep);
}

TEST_CASE("a run with only a down time ends when the player is up")
{
    Run run{{5.0f, 0.0f, 0.0f}};
    run.For(6.0f);
    CHECK(run.standUps == 1);
    CHECK(run.finishes == 1);
}

TEST_CASE("a down time longer than the other windows keeps the run going")
{
    Run run{{20.0f, 5.0f, 10.0f}};
    run.For(15.0f);
    CHECK(run.timeline.Active());
    CHECK(run.timeline.Down());
    run.For(5.1f);
    CHECK(run.standUps == 1);
    CHECK(run.finishes == 1);
}

TEST_CASE("pacify time counts down and the run finishes at the longest window")
{
    Run run{kTimings};
    run.For(10.0f);
    CHECK(run.timeline.PacifyRemaining() == doctest::Approx(20.0f).epsilon(0.01));
    run.For(20.1f);
    CHECK(run.finishes == 1);
    CHECK_FALSE(run.timeline.Active());
    CHECK(run.timeline.PacifyRemaining() == 0.0f);
}

TEST_CASE("all zero timings finish on the first step")
{
    Timeline timeline;
    timeline.Start({0.0f, 0.0f, 0.0f});
    CHECK(timeline.Advance(0.016f).finished);
    CHECK_FALSE(timeline.Active());
}

TEST_CASE("negative timings and deltas are treated as zero")
{
    Timeline timeline;
    timeline.Start({-1.0f, -1.0f, -1.0f});
    CHECK_FALSE(timeline.Down());
    CHECK(timeline.Advance(-5.0f).finished);
}

TEST_CASE("a stopped run reports nothing that was still due")
{
    Run run{kTimings};
    run.timeline.Stop();
    run.For(40.0f);
    CHECK(run.standUps == 0);
    CHECK_FALSE(run.timeline.Active());
    CHECK_FALSE(run.timeline.Protected());
}

TEST_CASE("starting again restarts every window")
{
    Run run{kTimings};
    run.For(8.0f);
    run.timeline.Start(kTimings);
    CHECK(run.timeline.Down());
    CHECK(run.timeline.PacifyRemaining() == 30.0f);
}

TEST_CASE("no ragdoll when it is off, in water or on a mount")
{
    CHECK(ShouldRagdoll(true, false, false));
    CHECK_FALSE(ShouldRagdoll(false, false, false));
    CHECK_FALSE(ShouldRagdoll(true, true, false));
    CHECK_FALSE(ShouldRagdoll(true, false, true));
}
