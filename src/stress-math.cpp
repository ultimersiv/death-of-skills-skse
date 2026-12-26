#include "stress-math.h"

#include <algorithm>

float DeathOfSkills::StressMath::Add(float a_current, float a_amount)
{
    // the cap holds what a death adds; stress already past it (Stress and Fear can go there) is left alone
    return (std::max)(a_current, std::clamp(a_current + a_amount, 0.0f, kMaxStress));
}
