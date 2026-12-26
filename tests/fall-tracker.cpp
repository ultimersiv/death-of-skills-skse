#include "fall-tracker.h"

#include <doctest/doctest.h>

namespace
{
using namespace DeathOfSkills::Falls;

constexpr float kMinDrop{600.0f};
constexpr float kFrame{0.1f};

Sample Ground(float a_x, float a_z = 0.0f)
{
    Sample sample;
    sample.here     = {a_x, 0.0f, a_z, 0.0f};
    sample.area     = 1;
    sample.onGround = true;
    return sample;
}

Sample Air(float a_x, float a_z)
{
    auto sample     = Ground(a_x, a_z);
    sample.onGround = false;
    sample.inAir    = true;
    return sample;
}

void Hold(Tracker& a_tracker, const Sample& a_sample, float a_seconds)
{
    for (float t = 0.0f; t < a_seconds - 1e-4f; t += kFrame)
    {
        a_tracker.Update(a_sample, kFrame, kMinDrop);
    }
}

// walks along x at 100 units a second, a frame at a time
void Walk(Tracker& a_tracker, float a_from, float a_to)
{
    for (auto x = a_from; x <= a_to + 1e-3f; x += 100.0f * kFrame)
    {
        a_tracker.Update(Ground(x), kFrame, kMinDrop);
    }
}

// drops straight down from a_z by a_height, 50 units a frame, without landing
void Fall(Tracker& a_tracker, float a_x, float a_z, float a_height)
{
    for (auto z = a_z; z > a_z - a_height + 1e-3f; z -= 50.0f)
    {
        a_tracker.Update(Air(a_x, z), kFrame, kMinDrop);
    }
}

// a paraglider's descent from a_from down to a_to: 16 units a frame, 160 a second
void Glide(Tracker& a_tracker, float a_from, float a_to)
{
    for (auto z = a_from; z >= a_to - 1e-3f; z -= 16.0f)
    {
        a_tracker.Update(Air(0.0f, z), kFrame, kMinDrop);
    }
}

// plain gravity, 9.8 metres a second squared; the slower a fall picks up speed, the longer it looks like a glide
constexpr float kGravity{686.0f};

// falls from a_z, starting at a_speed and picking up speed, until a_height down
void FreeFall(Tracker& a_tracker, float a_z, float a_speed, float a_height)
{
    auto t = 0.0f;
    auto z = a_z;
    while (a_z - z < a_height)
    {
        t += kFrame;
        z = a_z - a_speed * t - 0.5f * kGravity * t * t;
        a_tracker.Update(Air(0.0f, z), kFrame, kMinDrop);
    }
}
} // namespace

TEST_CASE("standing still for a second makes solid ground")
{
    Tracker tracker;
    Hold(tracker, Ground(0.0f), 0.5f);
    CHECK_FALSE(tracker.SolidGround());
    Hold(tracker, Ground(0.0f), 0.6f);
    REQUIRE(tracker.SolidGround());
    CHECK(tracker.SolidGround()->x == doctest::Approx(0.0f));
}

TEST_CASE("solid ground lags a second behind a walking player")
{
    Tracker tracker;
    Walk(tracker, 0.0f, 300.0f);
    REQUIRE(tracker.SolidGround());
    CHECK(tracker.SolidGround()->x < 300.0f - 100.0f + 1.0f);
    CHECK(tracker.SolidGround()->x >= 100.0f - 1.0f);
}

TEST_CASE("a long fall counts while it lasts, a short hop never")
{
    Tracker tracker;
    Hold(tracker, Ground(0.0f, 1000.0f), 2.0f);

    Fall(tracker, 0.0f, 1000.0f, 300.0f);
    CHECK_FALSE(tracker.LongFall());
    tracker.Update(Ground(0.0f, 700.0f), kFrame, kMinDrop);
    CHECK_FALSE(tracker.LongFall());

    Hold(tracker, Ground(0.0f, 700.0f), 1.0f);
    Fall(tracker, 0.0f, 700.0f, 700.0f);
    CHECK(tracker.LongFall());
}

TEST_CASE("landing from a long fall still counts for a moment, then not")
{
    Tracker tracker;
    Hold(tracker, Ground(0.0f, 1000.0f), 2.0f);
    Fall(tracker, 0.0f, 1000.0f, 950.0f);
    tracker.Update(Ground(0.0f, 0.0f), kFrame, kMinDrop);
    CHECK(tracker.LongFall());
    Hold(tracker, Ground(0.0f, 0.0f), kLandingSeconds - 2 * kFrame);
    CHECK(tracker.LongFall());
    Hold(tracker, Ground(0.0f, 0.0f), 3 * kFrame);
    CHECK_FALSE(tracker.LongFall());
}

TEST_CASE("a landing just past the height counts even if the fall did not a frame before")
{
    Tracker tracker;
    Hold(tracker, Ground(0.0f, 600.0f), 2.0f);
    tracker.Update(Air(0.0f, 100.0f), kFrame, kMinDrop);
    CHECK_FALSE(tracker.LongFall());
    tracker.Update(Ground(0.0f, -10.0f), kFrame, kMinDrop);
    CHECK(tracker.LongFall());
}

TEST_CASE("a jump is measured from its top")
{
    Tracker tracker;
    Hold(tracker, Ground(0.0f, 0.0f), 2.0f);
    tracker.Update(Air(0.0f, 100.0f), kFrame, kMinDrop);
    tracker.Update(Air(0.0f, -450.0f), kFrame, kMinDrop);
    CHECK_FALSE(tracker.LongFall());
    tracker.Update(Air(0.0f, -510.0f), kFrame, kMinDrop);
    CHECK(tracker.LongFall());
}

TEST_CASE("a glide down is no fall, however far")
{
    Tracker tracker;
    Hold(tracker, Ground(0.0f, 3000.0f), 2.0f);
    Glide(tracker, 3000.0f, 200.0f);
    CHECK_FALSE(tracker.LongFall());
    tracker.Update(Ground(0.0f, 0.0f), kFrame, kMinDrop);
    CHECK_FALSE(tracker.LongFall());
}

TEST_CASE("a lift on the wind and a glide back down is no fall")
{
    Tracker tracker;
    Hold(tracker, Ground(0.0f, 0.0f), 2.0f);
    for (auto z = 100.0f; z <= 2000.0f; z += 100.0f)
    {
        tracker.Update(Air(0.0f, z), kFrame, kMinDrop);
    }
    Glide(tracker, 2000.0f, 400.0f);
    CHECK_FALSE(tracker.LongFall());
}

TEST_CASE("a fall after a glide counts from where the glide ended")
{
    Tracker tracker;
    Hold(tracker, Ground(0.0f, 3000.0f), 2.0f);
    Glide(tracker, 3000.0f, 1512.0f);
    Fall(tracker, 0.0f, 1500.0f, 550.0f);
    CHECK_FALSE(tracker.LongFall());
    Fall(tracker, 0.0f, 950.0f, 100.0f);
    CHECK(tracker.LongFall());
}

TEST_CASE("a fall after a glide counts from where the glide ended, though it picks up speed slowly")
{
    Tracker tracker;
    Hold(tracker, Ground(0.0f, 3000.0f), 2.0f);
    Glide(tracker, 3000.0f, 1400.0f);
    FreeFall(tracker, 1400.0f, 160.0f, 590.0f);
    tracker.Update(Ground(0.0f, 780.0f), kFrame, kMinDrop);
    CHECK(tracker.LongFall());
}

TEST_CASE("a fall from rest is measured from the ledge, though it starts slow")
{
    Tracker tracker;
    Hold(tracker, Ground(0.0f, 1000.0f), 2.0f);
    FreeFall(tracker, 1000.0f, 0.0f, 605.0f);
    CHECK(tracker.LongFall());
}

TEST_CASE("hanging still in the air, as when caught on a rock, does not end a fall")
{
    Tracker tracker;
    Hold(tracker, Ground(0.0f, 1000.0f), 2.0f);
    Fall(tracker, 0.0f, 1000.0f, 400.0f);
    Hold(tracker, Air(0.0f, 650.0f), 1.0f);
    Fall(tracker, 0.0f, 650.0f, 350.0f);
    CHECK(tracker.LongFall());
}

TEST_CASE("a long fall lands on the ground, not in the air, and only for a moment")
{
    Tracker tracker;
    Hold(tracker, Ground(0.0f, 1000.0f), 2.0f);
    Fall(tracker, 0.0f, 1000.0f, 950.0f);
    REQUIRE(tracker.LongFall());
    CHECK_FALSE(tracker.Landed());
    tracker.Update(Ground(0.0f, 0.0f), kFrame, kMinDrop);
    CHECK(tracker.Landed());
    Hold(tracker, Ground(0.0f, 0.0f), kLandingSeconds + kFrame);
    CHECK_FALSE(tracker.Landed());
}

TEST_CASE("the ground kept through a fall is the ledge it started from")
{
    Tracker tracker;
    Hold(tracker, Ground(0.0f, 1000.0f), 2.0f);
    Fall(tracker, 0.0f, 1000.0f, 950.0f);
    tracker.Update(Ground(0.0f, 0.0f), kFrame, kMinDrop);
    REQUIRE(tracker.SolidGround());
    CHECK(tracker.SolidGround()->z == doctest::Approx(1000.0f));
}

TEST_CASE("neither on the ground nor in the air, as in a ragdoll, ends the fall")
{
    Tracker tracker;
    Hold(tracker, Ground(0.0f, 1000.0f), 2.0f);
    tracker.Update(Air(0.0f, 1200.0f), kFrame, kMinDrop);

    auto lying  = Air(0.0f, 0.0f);
    lying.inAir = false;
    Hold(tracker, lying, 2.0f);
    CHECK_FALSE(tracker.LongFall());
    CHECK(tracker.SolidGround());
}

TEST_CASE("a new cell or worldspace forgets the ground and the fall")
{
    Tracker tracker;
    Hold(tracker, Ground(0.0f, 1000.0f), 2.0f);
    Fall(tracker, 0.0f, 1000.0f, 800.0f);
    REQUIRE(tracker.LongFall());

    auto elsewhere = Air(0.0f, 150.0f);
    elsewhere.area = 2;
    tracker.Update(elsewhere, kFrame, kMinDrop);
    CHECK_FALSE(tracker.LongFall());
    CHECK_FALSE(tracker.SolidGround());
}

TEST_CASE("fast travel within the same worldspace forgets the ground")
{
    Tracker tracker;
    Hold(tracker, Ground(0.0f), 2.0f);
    tracker.Update(Ground(50000.0f), kFrame, kMinDrop);
    CHECK_FALSE(tracker.SolidGround());
    Hold(tracker, Ground(50000.0f), 1.0f);
    REQUIRE(tracker.SolidGround());
    CHECK(tracker.SolidGround()->x == doctest::Approx(50000.0f));
}

TEST_CASE("swimming, flying or riding forgets the ground and the fall")
{
    Tracker tracker;
    Hold(tracker, Ground(0.0f, 1000.0f), 2.0f);
    Fall(tracker, 0.0f, 1000.0f, 800.0f);
    REQUIRE(tracker.LongFall());

    auto swimming   = Air(0.0f, 150.0f);
    swimming.inAir  = false;
    swimming.exempt = true;
    tracker.Update(swimming, kFrame, kMinDrop);
    CHECK_FALSE(tracker.LongFall());
    CHECK_FALSE(tracker.SolidGround());
}

TEST_CASE("being put back ends the fall and keeps the ground, however far the move")
{
    Tracker tracker;
    Walk(tracker, 0.0f, 300.0f);
    const auto ground = tracker.SolidGround();
    REQUIRE(ground);
    // a long slide down and away from the ledge
    tracker.Update(Air(1000.0f, -500.0f), kFrame, kMinDrop);
    tracker.Update(Air(1900.0f, -1000.0f), kFrame, kMinDrop);
    tracker.Update(Ground(2800.0f, -1000.0f), kFrame, kMinDrop);
    REQUIRE(tracker.LongFall());

    tracker.PutBack(*ground);
    CHECK(tracker.PuttingBack());
    CHECK_FALSE(tracker.LongFall());

    // the game takes a frame or two to make the move
    Hold(tracker, Ground(2800.0f, -1000.0f), 2 * kFrame);
    CHECK(tracker.PuttingBack());
    tracker.Update(Ground(ground->x, ground->z), kFrame, kMinDrop);
    CHECK_FALSE(tracker.PuttingBack());
    REQUIRE(tracker.SolidGround());
    CHECK(tracker.SolidGround()->x == doctest::Approx(ground->x));
}

TEST_CASE("the move back up a cliff is not done while the player is still at its foot")
{
    Tracker tracker;
    Hold(tracker, Ground(0.0f, 1000.0f), 2.0f);
    Fall(tracker, 0.0f, 1000.0f, 950.0f);
    tracker.Update(Ground(0.0f, 0.0f), kFrame, kMinDrop);

    tracker.PutBack(*tracker.SolidGround());
    tracker.Update(Ground(0.0f, 0.0f), kFrame, kMinDrop);
    CHECK(tracker.PuttingBack());
    tracker.Update(Ground(0.0f, 1000.0f), kFrame, kMinDrop);
    CHECK_FALSE(tracker.PuttingBack());
}

TEST_CASE("a move that never happens is given up on, and the ground with it")
{
    Tracker tracker;
    Hold(tracker, Ground(0.0f), 2.0f);
    tracker.PutBack(*tracker.SolidGround());
    Hold(tracker, Ground(5000.0f), kPutBackSeconds + kFrame);
    CHECK_FALSE(tracker.PuttingBack());
    CHECK_FALSE(tracker.SolidGround());
}

TEST_CASE("a long fall does what the setting says")
{
    CHECK(Resolve(Mode::kSolidGround, true, true) == Mode::kSolidGround);
    CHECK(Resolve(Mode::kRealDeath, true, true) == Mode::kRealDeath);
    CHECK(Resolve(Mode::kInPlace, true, true) == Mode::kInPlace);
}

TEST_CASE("with no ground to go back to, a long fall is a real death")
{
    CHECK(Resolve(Mode::kSolidGround, true, false) == Mode::kRealDeath);
}

TEST_CASE("a death that is not a fall is left as it is, whatever the setting")
{
    CHECK(Resolve(Mode::kSolidGround, false, true) == Mode::kInPlace);
    CHECK(Resolve(Mode::kSolidGround, false, false) == Mode::kInPlace);
    CHECK(Resolve(Mode::kRealDeath, false, false) == Mode::kInPlace);
}
