#pragma once

#include <cstdint>
#include <optional>

namespace DeathOfSkills::Falls
{
// how long the player has to keep their footing before a spot counts as solid ground
inline constexpr float kFootingSeconds{1.0f};
// the death comes with the impact, so one this soon after a long drop is put down to it
inline constexpr float kLandingSeconds{0.5f};
// further than this sideways in one frame is fast travel or a script moving the player, not a fall
inline constexpr float kTeleportDistance{1024.0f};
// the game moves the player a frame or more after being asked; a move not done by then is taken to have failed
inline constexpr float kPutBackSeconds{5.0f};
// the game may settle the player a little off the spot
inline constexpr float kPutBackDistance{256.0f};
// coming down slower than this, in units a second, is a glide; a paraglider's is about 160
inline constexpr float kGlideSpeed{300.0f};
// a fall from rest passes kGlideSpeed sooner than this, so only a glide kept up this long counts as one
inline constexpr float kGlideSeconds{0.6f};
// slower than this the player is caught on something, not gliding, and the fall goes on
inline constexpr float kHoverSpeed{50.0f};

enum class Mode : std::int32_t
{
    kInPlace     = 0,
    kSolidGround = 1,
    kRealDeath   = 2,
};

struct Spot
{
    float x{0.0f};
    float y{0.0f};
    float z{0.0f};
    float heading{0.0f};
};

struct Sample
{
    Spot here;
    // the interior cell, or the worldspace outside; ground is never carried from one to another
    std::uint32_t area{0};
    bool onGround{false};
    bool inAir{false};
    // swimming, flying or riding, none of which ends in fall damage
    bool exempt{false};
};

// follows the player frame by frame: how far they are falling, and where they last stood firmly
class Tracker
{
  public:
    // a_minDrop is the height fall damage starts at
    void Update(const Sample& a_sample, float a_delta, float a_minDrop);
    void Reset();
    // ends the fall; the ground stays good, and the move there is not taken for a teleport
    void PutBack(const Spot& a_spot);

    // falling further than fall damage starts at, or just landed from such a fall
    bool LongFall() const { return m_falling || Landed(); }
    // just landed from a long fall, which is when it would hurt
    bool Landed() const { return m_landing > 0.0f; }
    // the spot held a second before the latest one, so walking off an edge does not put the player on its brink
    std::optional<Spot> SolidGround() const { return m_groundBefore ? m_groundBefore : m_ground; }
    bool PuttingBack() const { return m_putBack.has_value(); }

  private:
    void EndFall();

    std::optional<Spot> m_ground;
    std::optional<Spot> m_groundBefore;
    std::optional<Spot> m_lastFrame;
    std::optional<Spot> m_putBack;
    // the highest point since the player last stood on the ground
    std::optional<float> m_top;
    std::uint32_t m_area{0};
    float m_footing{0.0f};
    float m_landing{0.0f};
    float m_putBackWait{0.0f};
    float m_gliding{0.0f};
    // how fast the player came down in the last frame in the air
    float m_descent{0.0f};
    bool m_airborne{false};
    bool m_falling{false};
};

// what a death comes to under the setting, with or without a long fall and ground to go back to
Mode Resolve(Mode a_setting, bool a_longFall, bool a_haveGround);
} // namespace DeathOfSkills::Falls
