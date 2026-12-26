#include "stress-and-fear.h"

#include "pch.h"

#include "stress-math.h"

namespace
{
constexpr auto kPlugin = "Stress and Fear.esp";

// globals keep their editor ID in game, so a version that renumbers these turns this off instead of writing elsewhere
constexpr RE::FormID kTotalID{0x801};
constexpr auto kTotalEditorID = "Stress_Total";
constexpr RE::FormID kEnabledID{0x8A5};
constexpr auto kEnabledEditorID = "Stress_Enabled";

// set once at kDataLoaded; the menu reads g_total from the render thread
std::atomic<RE::TESGlobal*> g_total{nullptr};
std::atomic<RE::TESGlobal*> g_enabled{nullptr};

RE::TESGlobal* Global(RE::TESDataHandler* a_handler, RE::FormID a_id, std::string_view a_editorID)
{
    auto* global = a_handler->LookupForm<RE::TESGlobal>(a_id, kPlugin);
    return global && a_editorID == global->GetFormEditorID() ? global : nullptr;
}
} // namespace

void DeathOfSkills::StressAndFear::Load()
{
    auto* handler    = RE::TESDataHandler::GetSingleton();
    const auto* file = handler ? handler->LookupModByName(kPlugin) : nullptr;
    // the file list holds every plugin in Data, ticked or not
    if (!file || file->GetCompileIndex() == 0xFF)
    {
        return;
    }

    auto* total   = Global(handler, kTotalID, kTotalEditorID);
    auto* enabled = Global(handler, kEnabledID, kEnabledEditorID);
    if (!total || !enabled)
    {
        logs::warn("{} is loaded but its stress globals are not the ones expected; stress is left alone", kPlugin);
        return;
    }

    g_total   = total;
    g_enabled = enabled;
    logs::info("found {}", kPlugin);
}

bool DeathOfSkills::StressAndFear::Installed()
{
    return g_total.load() != nullptr;
}

std::optional<DeathOfSkills::StressAndFear::Change> DeathOfSkills::StressAndFear::AddStress(float a_amount)
{
    auto* total   = g_total.load();
    auto* enabled = g_enabled.load();
    if (a_amount <= 0.0f || !total || !enabled || enabled->value <= 0.0f)
    {
        return std::nullopt;
    }

    // its scripts and the conditions on its stress effects read the global each time, so setting it is enough
    const Change change{total->value, StressMath::Add(total->value, a_amount)};
    total->value = change.after;
    logs::info("stress {} -> {}", change.before, change.after);
    return change;
}
