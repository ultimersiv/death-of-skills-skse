#include "pch.h"

#include "config.h"
#include "death-defiance.h"
#include "essential.h"
#include "events.h"
#include "falls.h"
#include "language.h"
#include "notification.h"
#include "recovery.h"
#include "serialization.h"
#include "stress-and-fear.h"
#include "ui.h"

namespace
{
// told once per session, so a missing requirement does not nag on every load
bool g_warnedMissing{false};

struct PlayerUpdate
{
    static void thunk(RE::PlayerCharacter* a_player, float a_delta)
    {
        func(a_player, a_delta);
        DeathOfSkills::Falls::Update(a_player, a_delta);
        DeathOfSkills::Essential::Update(a_player);
        DeathOfSkills::Recovery::Tick(a_player, a_delta);
    }

    static inline REL::Relocation<decltype(thunk)> func;
};

void InstallHooks()
{
    // Actor::Update is 0AD on SE/AE; VR adds two virtuals before it
    const std::size_t index = REL::Module::IsVR() ? 0xAF : 0xAD;

    REL::Relocation<std::uintptr_t> vtbl{RE::VTABLE_PlayerCharacter[0]};
    PlayerUpdate::func = vtbl.write_vfunc(index, PlayerUpdate::thunk);
}

void OnGameStarted()
{
    DeathOfSkills::Recovery::OnGameLoaded();
    if (DeathOfSkills::DeathDefiance::Failed() && !g_warnedMissing)
    {
        g_warnedMissing = true;
        DeathOfSkills::ShowNotification(
            DeathOfSkills::Language::Text().CStr(DeathOfSkills::Translation::Key::kNotifyNeedsDds));
    }
}

void OnMessage(SKSE::MessagingInterface::Message* a_message)
{
    if (!a_message)
    {
        return;
    }

    switch (a_message->type)
    {
        // every plugin is loaded by now, so the framework can be found whatever the load order
        case SKSE::MessagingInterface::kPostLoad:
            DeathOfSkills::UI::Register();
            break;
        case SKSE::MessagingInterface::kDataLoaded:
            // first, so everything after it already speaks the game's language
            DeathOfSkills::Language::Load();
            DeathOfSkills::DeathDefiance::Register();
            DeathOfSkills::Events::Register();
            DeathOfSkills::StressAndFear::Load();
            DeathOfSkills::Falls::Load();
            break;
        case SKSE::MessagingInterface::kPostLoadGame:
        case SKSE::MessagingInterface::kNewGame:
            OnGameStarted();
            break;
        default:
            break;
    }
}
} // namespace

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
    SKSE::Init(a_skse);
    DeathOfSkills::Config::Load();
    DeathOfSkills::Serialization::Register();
    // a plugin that returns false is unloaded, so the hook goes in only once nothing else can fail
    if (!SKSE::GetMessagingInterface()->RegisterListener(OnMessage))
    {
        logs::error("failed to register messaging listener");
        return false;
    }
    InstallHooks();
    return true;
}
