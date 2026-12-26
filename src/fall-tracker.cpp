#include "fall-tracker.h"

#include <algorithm>

namespace
{
using DeathOfSkills::Falls::Spot;

bool Within(const Spot& a_from, const Spot& a_to, float a_distance)
{
    const auto dx = a_to.x - a_from.x;
    const auto dy = a_to.y - a_from.y;
    return dx * dx + dy * dy <= a_distance * a_distance;
}

// the spot is usually straight above where the player landed, so height has to count too
bool Reached(const Spot& a_spot, const Spot& a_here)
{
    const auto dz = a_here.z - a_spot.z;
    return Within(a_spot, a_here, DeathOfSkills::Falls::kPutBackDistance) &&
           dz * dz <= DeathOfSkills::Falls::kPutBackDistance * DeathOfSkills::Falls::kPutBackDistance;
}

// units a second the player came down since the last frame, below zero when rising
std::optional<float> Descent(const std::optional<Spot>& a_lastFrame, const Spot& a_here, float a_delta)
{
    if (!a_lastFrame || a_delta <= 0.0f)
    {
        return std::nullopt;
    }
    return (a_lastFrame->z - a_here.z) / a_delta;
}
} // namespace

void DeathOfSkills::Falls::Tracker::Update(const Sample& a_sample, float a_delta, float a_minDrop)
{
    const auto& here = a_sample.here;
    if (a_sample.area != m_area)
    {
        Reset();
        m_area = a_sample.area;
    }

    if (m_putBack)
    {
        if (!Reached(*m_putBack, here))
        {
            m_putBackWait -= a_delta;
            if (m_putBackWait > 0.0f)
            {
                return;
            }
            // never got there, so wherever the player is now is unknown ground
            Reset();
        }
        m_putBack.reset();
        m_lastFrame = here;
    }

    const auto descent = Descent(m_lastFrame, here, a_delta);
    if (m_lastFrame && !Within(*m_lastFrame, here, kTeleportDistance))
    {
        Reset();
    }
    m_lastFrame = here;
    m_landing   = (std::max)(m_landing - a_delta, 0.0f);

    // a ride or a swim can end far from where the player last stood
    if (a_sample.exempt)
    {
        Reset();
        return;
    }

    if (a_sample.inAir)
    {
        m_footing       = 0.0f;
        const auto slow = descent && *descent >= kHoverSpeed && *descent < kGlideSpeed;
        m_gliding       = slow ? m_gliding + a_delta : 0.0f;
        // a glide does no harm, so the fall starts where it ends, once the player picks up speed
        const auto glide = slow && m_gliding >= kGlideSeconds && *descent <= m_descent;
        m_top            = glide ? here.z : (std::max)(m_top.value_or(here.z), here.z);
        m_descent        = descent.value_or(m_descent);
        m_airborne       = true;
        m_falling        = *m_top - here.z >= a_minDrop;
        return;
    }

    if (m_airborne && m_top && *m_top - here.z >= a_minDrop)
    {
        m_landing = kLandingSeconds;
    }
    m_airborne = false;
    m_falling  = false;
    m_gliding  = 0.0f;
    m_descent  = 0.0f;

    if (!a_sample.onGround)
    {
        m_top.reset();
        m_footing = 0.0f;
        return;
    }

    m_top = here.z;
    m_footing += a_delta;
    if (m_footing >= kFootingSeconds)
    {
        m_groundBefore = m_ground;
        m_ground       = here;
        m_footing      = 0.0f;
    }
}

void DeathOfSkills::Falls::Tracker::Reset()
{
    m_ground.reset();
    m_groundBefore.reset();
    m_putBack.reset();
    m_footing = 0.0f;
    EndFall();
}

void DeathOfSkills::Falls::Tracker::PutBack(const Spot& a_spot)
{
    EndFall();
    m_putBack     = a_spot;
    m_putBackWait = kPutBackSeconds;
}

void DeathOfSkills::Falls::Tracker::EndFall()
{
    m_top.reset();
    m_landing  = 0.0f;
    m_gliding  = 0.0f;
    m_descent  = 0.0f;
    m_airborne = false;
    m_falling  = false;
}

DeathOfSkills::Falls::Mode DeathOfSkills::Falls::Resolve(Mode a_setting, bool a_longFall, bool a_haveGround)
{
    if (!a_longFall || a_setting == Mode::kInPlace)
    {
        return Mode::kInPlace;
    }
    if (a_setting == Mode::kSolidGround && a_haveGround)
    {
        return Mode::kSolidGround;
    }
    return Mode::kRealDeath;
}
