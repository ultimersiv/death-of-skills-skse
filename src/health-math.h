#pragma once

namespace DeathOfSkills::HealthMath
{
// health to add so the actor ends at a_percent of a_max; never takes health away
float RestoreAmount(float a_current, float a_max, float a_percent);
} // namespace DeathOfSkills::HealthMath
