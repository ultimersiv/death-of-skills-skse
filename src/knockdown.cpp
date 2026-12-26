#include "knockdown.h"

#include "pch.h"

namespace
{
// a knock just in front tips the player over backwards without throwing them across the room
constexpr float kKnockOffset{20.0f};
constexpr float kKnockForce{1.0f};
} // namespace

void DeathOfSkills::Knockdown::Begin(RE::PlayerCharacter* a_player)
{
    auto* process = a_player ? a_player->GetActorRuntimeData().currentProcess : nullptr;
    if (!process)
    {
        return;
    }

    const auto heading = a_player->GetAngleZ();
    auto origin        = a_player->GetPosition();
    origin.x += kKnockOffset * std::sin(heading);
    origin.y += kKnockOffset * std::cos(heading);
    process->KnockExplosion(a_player, origin, kKnockForce);
}

bool DeathOfSkills::Knockdown::OnFeet(RE::PlayerCharacter* a_player)
{
    if (!a_player || a_player->IsInRagdollState())
    {
        return false;
    }

    const auto* state = a_player->AsActorState();
    return state && state->GetKnockState() == RE::KNOCK_STATE_ENUM::kNormal;
}
