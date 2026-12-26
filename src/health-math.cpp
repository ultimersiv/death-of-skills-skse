#include "health-math.h"

#include <algorithm>

float DeathOfSkills::HealthMath::RestoreAmount(float a_current, float a_max, float a_percent)
{
    const auto target = (std::max)(a_max, 0.0f) * std::clamp(a_percent, 0.0f, 100.0f) / 100.0f;
    return (std::max)(target - a_current, 0.0f);
}
