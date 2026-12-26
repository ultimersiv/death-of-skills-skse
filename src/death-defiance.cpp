#include "death-defiance.h"

#include "pch.h"

#include "config.h"
#include "death-defiance-api.h"
#include "essential.h"
#include "falls.h"
#include "recovery.h"

namespace
{
constexpr auto kModule = "DeathDefianceSystem.dll";
constexpr auto kExport = "DDS_RequestInterfaceImpl";

// set once at kDataLoaded; the menu reads them from the render thread
std::atomic<std::int32_t> g_priority{-1};
std::atomic<bool> g_failed{false};

class DeathRegister final : public DDS::DeathRegisterBase
{
  public:
    // also asked outside deaths, to decide whether a killmove may start, so it must stay cheap and change nothing
    DDS::MortalState GetDeathState(RE::Actor* a_target, RE::Actor*, bool a_instant) override
    {
        // zero-damage deaths, such as a script's Kill() in a Black Book's void, stay real
        const auto prevent = !a_instant && a_target && a_target->IsPlayerRef() &&
                             DeathOfSkills::Config::enabled.GetValue() && !DeathOfSkills::Falls::LetDie() &&
                             !DeathOfSkills::Essential::LeftToGame();
        return prevent ? DDS::MortalState::Immortal : DDS::MortalState::Death;
    }

    // only called when this register prevented the death, so the target is the player
    void OnDefyDeath(DDS::DeathDefianceData& a_data) override
    {
        const auto* killer = a_data.size > offsetof(DDS::DeathDefianceData, attacker) ? a_data.attacker : nullptr;
        DeathOfSkills::Recovery::OnPreventedDeath(killer ? killer->GetFormID() : 0);
    }

    RE::BSString GetEventName(DDS::DeathDefianceData&) override { return "DeathOfSkills"; }
};

DDS::InterfaceVersion1* RequestInterface()
{
    const auto module = REX::W32::GetModuleHandleA(kModule);
    if (!module)
    {
        logs::error("{} not found; deaths stay vanilla", kModule);
        return nullptr;
    }

    const auto request = reinterpret_cast<DDS::RequestInterface_t>(REX::W32::GetProcAddress(module, kExport));
    if (!request)
    {
        logs::error("{} has no {}; deaths stay vanilla", kModule, kExport);
        return nullptr;
    }

    auto* api = static_cast<DDS::InterfaceVersion1*>(request(DDS::Version1));
    if (!api)
    {
        logs::error("{} does not offer interface version 1; deaths stay vanilla", kModule);
    }
    return api;
}
} // namespace

void DeathOfSkills::DeathDefiance::Register()
{
    auto* api = RequestInterface();
    if (!api)
    {
        g_failed = true;
        return;
    }

    // kept for the rest of the session; the system has no way to take a register back
    static DeathRegister reg;
    const auto priority = Config::Priority();
    api->Register(&reg, static_cast<float>(priority));
    g_priority = priority;
    logs::info("registered with Death Defiance System at priority {}", priority);
}

bool DeathOfSkills::DeathDefiance::Failed()
{
    return g_failed;
}

std::optional<std::int32_t> DeathOfSkills::DeathDefiance::Priority()
{
    const auto priority = g_priority.load();
    return priority >= 0 ? std::optional{priority} : std::nullopt;
}
