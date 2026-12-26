#pragma once

#include <cstdint>

namespace DeathOfSkills::GoldLoss
{
// gold a death costs: a_percent of a_carried, times the death streak's multiplier
std::int32_t Amount(std::int32_t a_carried, float a_percent, std::int32_t a_multiplier);
} // namespace DeathOfSkills::GoldLoss
