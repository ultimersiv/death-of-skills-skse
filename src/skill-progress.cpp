#include "skill-progress.h"

#include <algorithm>
#include <cmath>

namespace
{
// how far the stored threshold may drift from the formula and still count as vanilla's
constexpr float kTolerance{0.01f};
} // namespace

float DeathOfSkills::SkillProgress::Threshold(float a_level, const Curve& a_curve)
{
    return a_curve.improveMult * std::pow((std::max)(a_level, 0.0f), a_curve.exponent) + a_curve.improveOffset;
}

std::optional<float> DeathOfSkills::SkillProgress::ThresholdBelow(float a_threshold, float a_level,
                                                                  const Curve& a_curve)
{
    if (a_threshold <= 0.0f || std::abs(Threshold(a_level, a_curve) - a_threshold) > a_threshold * kTolerance)
    {
        return std::nullopt;
    }

    const auto below = Threshold(a_level - 1.0f, a_curve);
    return below > 0.0f ? std::optional{below} : std::nullopt;
}
