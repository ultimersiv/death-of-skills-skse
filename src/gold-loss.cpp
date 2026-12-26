#include "gold-loss.h"

#include <algorithm>
#include <cmath>

std::int32_t DeathOfSkills::GoldLoss::Amount(std::int32_t a_carried, float a_percent, std::int32_t a_multiplier)
{
    if (a_carried <= 0)
    {
        return 0;
    }

    const auto percent = std::clamp(a_percent * static_cast<float>((std::max)(a_multiplier, 1)), 0.0f, 100.0f);
    return static_cast<std::int32_t>(std::lround(static_cast<float>(a_carried) * percent / 100.0f));
}
