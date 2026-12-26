#include "recovery-timeline.h"

#include <algorithm>

bool DeathOfSkills::Recovery::ShouldRagdoll(bool a_enabled, bool a_swimming, bool a_mounted)
{
    return a_enabled && !a_swimming && !a_mounted;
}

void DeathOfSkills::Recovery::Timeline::Start(const Timings& a_timings)
{
    m_timings   = {(std::max)(a_timings.down, 0.0f), (std::max)(a_timings.protect, 0.0f),
                   (std::max)(a_timings.pacify, 0.0f)};
    m_elapsed   = 0.0f;
    m_nextSweep = kSweepInterval;
    m_active    = true;
    m_down      = m_timings.down > 0.0f;
}

void DeathOfSkills::Recovery::Timeline::Stop()
{
    m_active = false;
    m_down   = false;
}

DeathOfSkills::Recovery::Actions DeathOfSkills::Recovery::Timeline::Advance(float a_delta)
{
    Actions actions;
    if (!m_active)
    {
        return actions;
    }

    m_elapsed += (std::max)(a_delta, 0.0f);

    if (m_down && m_elapsed >= m_timings.down)
    {
        m_down          = false;
        actions.standUp = true;
    }

    // a long frame earns one sweep, not a burst of them
    if (m_elapsed < m_timings.pacify && m_elapsed >= m_nextSweep)
    {
        m_nextSweep   = m_elapsed + kSweepInterval;
        actions.sweep = true;
    }

    // once the player is up, the down time no longer holds the run open
    const auto down = m_down ? m_timings.down : 0.0f;
    if (m_elapsed >= (std::max)({down, m_timings.protect, m_timings.pacify}))
    {
        m_active         = false;
        m_down           = false;
        actions.finished = true;
    }

    return actions;
}

bool DeathOfSkills::Recovery::Timeline::StandUpIfOnFeet(bool a_onFeet)
{
    if (!Down() || !a_onFeet || m_elapsed < kMinDownSeconds)
    {
        return false;
    }

    m_down = false;
    return true;
}

bool DeathOfSkills::Recovery::Timeline::Protected() const
{
    return m_active && m_elapsed < m_timings.protect;
}

float DeathOfSkills::Recovery::Timeline::ProtectRemaining() const
{
    return m_active ? (std::max)(m_timings.protect - m_elapsed, 0.0f) : 0.0f;
}

float DeathOfSkills::Recovery::Timeline::PacifyRemaining() const
{
    return m_active ? (std::max)(m_timings.pacify - m_elapsed, 0.0f) : 0.0f;
}
