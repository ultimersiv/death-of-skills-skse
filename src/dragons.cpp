#include "dragons.h"

#include "pch.h"

#include "enemies.h"

namespace
{
namespace DragonSouls = DeathOfSkills::DragonSouls;

// the death event can come off the main thread
std::mutex g_lock;
DragonSouls::Ledger g_ledger;

// the modifier Papyrus ModActorValue changes, which is how vanilla hands out a dragon's soul
void ModSouls(RE::PlayerCharacter* a_player, float a_souls)
{
    a_player->AsActorValueOwner()->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kPermanent, RE::ActorValue::kDragonSouls,
                                                 a_souls);
}
} // namespace

std::int32_t DeathOfSkills::Dragons::TakeSouls(RE::PlayerCharacter* a_player, RE::Actor* a_dragon,
                                               std::int32_t a_perDeath)
{
    if (!a_player || !a_dragon || a_perDeath <= 0 || a_dragon->IsDead())
    {
        return 0;
    }

    const auto have  = a_player->AsActorValueOwner()->GetActorValue(RE::ActorValue::kDragonSouls);
    const auto souls = DragonSouls::ToTake(have, a_perDeath);
    if (souls <= 0)
    {
        logs::info("dragon {} found no dragon souls to take", a_dragon->GetName());
        return 0;
    }
    ModSouls(a_player, -static_cast<float>(souls));

    std::uint32_t lost{0};
    std::uint32_t held{0};
    {
        const std::scoped_lock lock{g_lock};
        lost = g_ledger.Add(a_dragon->GetFormID(), static_cast<std::uint32_t>(souls));
        held = g_ledger.Total();
    }
    logs::info("dragon {} ({:08X}) took {} of {:.0f} dragon souls; dragons now hold {}", a_dragon->GetName(),
               a_dragon->GetFormID(), souls, have, held);
    if (lost > 0)
    {
        logs::warn("{} dragon souls lost: the dragon that took them longest ago was forgotten to make room", lost);
    }
    return souls;
}

void DeathOfSkills::Dragons::OnDeath(const RE::TESObjectREFR* a_dying)
{
    // a form ID left by a dragon that is gone can come back on something else
    const auto* actor = a_dying ? a_dying->As<RE::Actor>() : nullptr;
    if (!actor || !Enemies::IsDragon(actor))
    {
        return;
    }

    std::uint32_t souls{0};
    {
        const std::scoped_lock lock{g_lock};
        souls = g_ledger.Release(a_dying->GetFormID());
    }
    if (souls > 0)
    {
        logs::info("dragon {} ({:08X}) died; {} dragon souls come back", a_dying->GetName(), a_dying->GetFormID(),
                   souls);
    }
}

std::int32_t DeathOfSkills::Dragons::ReturnOwed(RE::PlayerCharacter* a_player)
{
    if (!a_player)
    {
        return 0;
    }

    std::uint32_t owed{0};
    {
        const std::scoped_lock lock{g_lock};
        owed = g_ledger.TakeOwed();
    }
    if (owed == 0)
    {
        return 0;
    }
    ModSouls(a_player, static_cast<float>(owed));
    logs::info("{} dragon souls given back", owed);
    return static_cast<std::int32_t>(owed);
}

DeathOfSkills::DragonSouls::Saved DeathOfSkills::Dragons::Contents()
{
    const std::scoped_lock lock{g_lock};
    return g_ledger.Contents();
}

void DeathOfSkills::Dragons::Restore(DragonSouls::Saved a_saved)
{
    const std::scoped_lock lock{g_lock};
    g_ledger.Restore(std::move(a_saved));
}
