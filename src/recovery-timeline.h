#pragma once

namespace DeathOfSkills::Recovery
{
inline constexpr float kSweepInterval{0.5f};

// the game gets a ragdolled player up on its own; this is only how long to wait for it at most
inline constexpr float kDownTimeout{10.0f};
// a knock takes a moment to land, and until it has the player still reads as standing
inline constexpr float kMinDownSeconds{0.5f};

// a ragdoll in water or on a mount goes wrong, so those get none
bool ShouldRagdoll(bool a_enabled, bool a_swimming, bool a_mounted);

struct Timings
{
    float down;    // longest the player may stay on the ground
    float protect; // seconds further deaths are absorbed
    float pacify;  // seconds enemies are kept calm
};

struct Actions
{
    bool standUp{false};
    bool sweep{false};
    bool finished{false};
};

// seconds since a prevented death, and what falls due as they pass
class Timeline
{
  public:
    // the first sweep is the caller's, made at the death itself
    void Start(const Timings& a_timings);
    // ends the run without reporting anything that was still due
    void Stop();
    Actions Advance(float a_delta);

    // true once, when the player is seen back on their feet before the down time runs out
    bool StandUpIfOnFeet(bool a_onFeet);

    bool Active() const { return m_active; }
    bool Down() const { return m_active && m_down; }
    bool Protected() const;
    float ProtectRemaining() const;
    float PacifyRemaining() const;

  private:
    Timings m_timings{};
    float m_elapsed{0.0f};
    float m_nextSweep{0.0f};
    bool m_active{false};
    bool m_down{false};
};
} // namespace DeathOfSkills::Recovery
