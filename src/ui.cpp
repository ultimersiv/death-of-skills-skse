#include "ui.h"

#include "pch.h"

#include "config.h"
#include "death-defiance.h"
#include "essential.h"
#include "language.h"
#include "recovery.h"
#include "skills.h"
#include "stress-and-fear.h"

// the framework header pulls in windows.h and is not warning clean
#pragma warning(push, 0)
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <SKSEMenuFramework.h>
#pragma warning(pop)

namespace
{
namespace Config      = DeathOfSkills::Config;
namespace Translation = DeathOfSkills::Translation;
using Translation::Key;

// the menu's own names stay English: they are set at kPostLoad, before the game's language is known
constexpr auto kSection     = "Death of Skills";
constexpr auto kGeneralPage = "General";
constexpr auto kLossPage    = "Skill Loss";
constexpr ImGuiMCP::ImVec4 kWarningColor{1.0f, 0.4f, 0.4f, 1.0f};

// every framework export the pages call; an older build missing one would crash on first render
constexpr const char* kExports[]{
    "AddSectionItem",
    "igBeginDisabled",
    "igBeginPopupModal",
    "igButton",
    "igCheckbox",
    "igCloseCurrentPopup",
    "igCollapsingHeader_TreeNodeFlags",
    "igEndDisabled",
    "igEndPopup",
    "igIsItemDeactivatedAfterEdit",
    "igOpenPopup_Str",
    "igPopID",
    "igPushID_Str",
    "igRadioButton_IntPtr",
    "igSameLine",
    "igSeparator",
    "igSeparatorText",
    "igSetItemTooltipV",
    "igSliderFloat",
    "igSliderInt",
    "igSpacing",
    "igTextV",
    "igTextColoredV",
    "igTextWrappedV",
};

const char* Str(Key a_key)
{
    return DeathOfSkills::Language::Text().CStr(a_key);
}

// ### keeps the ID off the text, so two translations that read alike cannot clash
std::string Label(Key a_key, std::string_view a_id)
{
    return std::format("{}###{}", DeathOfSkills::Language::Text().Get(a_key), a_id);
}

// set when the last write to the custom ini failed, cleared by the next good one
bool g_writeFailed{false};

Config::Entry* const kGeneralEntries[]{
    &Config::enabled,
    &Config::popup,
    &Config::notify,
    &Config::firstDeath,
    &Config::patron,
    &Config::quiz,
    &Config::reveal,
    &Config::healthPercent,
    &Config::restoreStaminaMagicka,
    &Config::ragdoll,
    &Config::protectSeconds,
    &Config::ethereal,
    &Config::pacifySeconds,
    &Config::radius,
    &Config::calmFollowers,
    &Config::enemyHealthPercent,
    &Config::restoreBossHealth,
    &Config::goldPercent,
    &Config::creaturesTakeGold,
    &Config::soulsPerDeath,
    &Config::fallMode,
    &Config::stressPerDeath,
    &Config::priority,
};

std::vector<Config::Entry*> LossEntries()
{
    std::vector<Config::Entry*> entries{
        &Config::progressPercent, &Config::loseLevels,   &Config::minimumLevel,
        &Config::skillCount,      &Config::streakMax,    &Config::resetOnSleep,
        &Config::minSleepHours,   &Config::sleepsNeeded, &Config::resetOnCure,
    };
    for (auto& skill : Config::skills)
    {
        entries.push_back(&skill);
    }
    return entries;
}

void Commit(std::span<Config::Entry* const> a_entries)
{
    g_writeFailed = !Config::Persist(a_entries);
}

void Commit(Config::Entry& a_entry)
{
    g_writeFailed = !Config::Persist(a_entry);
}

// keyed by the ini entry, so equal labels never collide
void PushEntryID(const Config::Entry& a_entry)
{
    ImGuiMCP::PushID(a_entry.section);
    ImGuiMCP::PushID(a_entry.key);
}

void PopEntryID()
{
    ImGuiMCP::PopID();
    ImGuiMCP::PopID();
}

void Help(const char* a_help)
{
    if (a_help)
    {
        ImGuiMCP::SetItemTooltip("%s", a_help);
    }
}

void Toggle(Config::Bool& a_setting, const char* a_label, const char* a_help)
{
    PushEntryID(a_setting);
    auto value = a_setting.GetValue();
    if (ImGuiMCP::Checkbox(a_label, &value))
    {
        a_setting.SetValue(value);
        Commit(a_setting);
    }
    Help(a_help);
    PopEntryID();
}

// a_zero names what zero means, or is null when zero is just a number
template <class T>
void Slider(Config::Setting<T>& a_setting, const char* a_label, T a_min, T a_max, const char* a_format,
            const char* a_zero, const char* a_help)
{
    PushEntryID(a_setting);
    // an out-of-range ini value shows clamped and is only rewritten once edited
    auto value         = std::clamp(a_setting.GetValue(), a_min, a_max);
    const auto zero    = a_zero ? Translation::PrintfSafe(a_zero) : std::string{};
    const auto* format = value == T{} && a_zero ? zero.c_str() : a_format;

    bool changed{false};
    if constexpr (std::is_same_v<T, float>)
    {
        changed = ImGuiMCP::SliderFloat(a_label, &value, a_min, a_max, format, ImGuiMCP::ImGuiSliderFlags_AlwaysClamp);
    }
    else
    {
        changed = ImGuiMCP::SliderInt(a_label, &value, a_min, a_max, format, ImGuiMCP::ImGuiSliderFlags_AlwaysClamp);
    }
    if (changed)
    {
        a_setting.SetValue(value);
    }

    // the file is written once the drag ends, not on every frame of it
    if (ImGuiMCP::IsItemDeactivatedAfterEdit())
    {
        Commit(a_setting);
    }
    Help(a_help);
    PopEntryID();
}

// one radio button per choice, the setting holding the chosen index plus a_first
void Choice(Config::I32& a_setting, const char* a_label, std::span<const Key> a_options, const char* a_help,
            int a_first = 0)
{
    PushEntryID(a_setting);
    ImGuiMCP::Text("%s", a_label);
    Help(a_help);
    auto value = a_setting.GetValue();
    for (std::size_t i = 0; i < a_options.size(); ++i)
    {
        ImGuiMCP::SameLine();
        if (ImGuiMCP::RadioButton(Label(a_options[i], std::to_string(i)).c_str(), &value,
                                  static_cast<int>(i) + a_first))
        {
            a_setting.SetValue(value);
            Commit(a_setting);
        }
    }
    PopEntryID();
}

// the loaded character's own, kept in their saves rather than the ini
void CurrentPatron()
{
    if (!DeathOfSkills::Recovery::InGame())
    {
        return;
    }

    constexpr Key kOptions[]{Key::kMenuPatronNone, Key::kPatronAkatosh,      Key::kPatronArkay,
                             Key::kPatronTsun,     Key::kPatronHermaeusMora, Key::kPatronSanguine};
    ImGuiMCP::PushID("current-patron");
    ImGuiMCP::Text("%s", Str(Key::kMenuPatronCurrent));
    Help(Str(Key::kMenuPatronCurrentHelp));
    auto value = DeathOfSkills::Recovery::Patron();
    for (std::size_t i = 0; i < std::size(kOptions); ++i)
    {
        ImGuiMCP::SameLine();
        if (ImGuiMCP::RadioButton(Label(kOptions[i], std::to_string(i)).c_str(), &value, static_cast<int>(i) - 1))
        {
            DeathOfSkills::Recovery::SetPatron(value);
        }
    }
    ImGuiMCP::PopID();
}

void WriteWarning()
{
    if (g_writeFailed)
    {
        ImGuiMCP::TextColored(kWarningColor, "%s", Str(Key::kMenuWriteFailed));
    }
}

void ResetButton(const char* a_page, std::span<Config::Entry* const> a_entries)
{
    const auto& text = DeathOfSkills::Language::Text();
    const auto popup = Label(Key::kMenuResetTitle, "reset-popup");

    ImGuiMCP::Spacing();
    ImGuiMCP::Separator();
    if (ImGuiMCP::Button(Label(Key::kMenuReset, "reset").c_str()))
    {
        ImGuiMCP::OpenPopup(popup.c_str());
    }

    if (ImGuiMCP::BeginPopupModal(popup.c_str(), nullptr, ImGuiMCP::ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGuiMCP::Text("%s", text.Fill(Key::kMenuResetQuestion, {{"page", a_page}}).c_str());
        if (ImGuiMCP::Button(Label(Key::kMenuYes, "yes").c_str()))
        {
            for (auto* entry : a_entries)
            {
                entry->Reset();
            }
            Commit(a_entries);
            ImGuiMCP::CloseCurrentPopup();
        }
        ImGuiMCP::SameLine();
        if (ImGuiMCP::Button(Label(Key::kMenuNo, "no").c_str()))
        {
            ImGuiMCP::CloseCurrentPopup();
        }
        ImGuiMCP::EndPopup();
    }
}

void __stdcall RenderGeneral()
{
    const auto& text = DeathOfSkills::Language::Text();
    WriteWarning();

    Toggle(Config::enabled, Str(Key::kMenuEnable), Str(Key::kMenuEnableHelp));
    if (const auto cause = DeathOfSkills::Essential::Reason())
    {
        const auto reason = DeathOfSkills::Essential::Describe(*cause, text);
        ImGuiMCP::TextColored(kWarningColor, "%s", text.Fill(Key::kMenuStandingAside, {{"reason", reason}}).c_str());
    }
    if (DeathOfSkills::DeathDefiance::Failed())
    {
        ImGuiMCP::TextColored(kWarningColor, "%s", Str(Key::kMenuDdsMissing));
    }

    // switched off, the rest keeps its values but cannot be edited
    ImGuiMCP::BeginDisabled(!Config::enabled.GetValue());

    ImGuiMCP::SeparatorText(Str(Key::kMenuNotification));
    Toggle(Config::popup, Str(Key::kMenuPopup), Str(Key::kMenuPopupHelp));
    Toggle(Config::notify, Str(Key::kMenuNotify), Str(Key::kMenuNotifyHelp));
    Toggle(Config::firstDeath, Str(Key::kMenuFirstDeath), Str(Key::kMenuFirstDeathHelp));
    constexpr Key kPatrons[]{Key::kMenuPatronAsk, Key::kPatronAkatosh,      Key::kPatronArkay,
                             Key::kPatronTsun,    Key::kPatronHermaeusMora, Key::kPatronSanguine};
    Choice(Config::patron, Str(Key::kMenuPatronDefault), kPatrons, Str(Key::kMenuPatronDefaultHelp), -1);
    CurrentPatron();
    Toggle(Config::quiz, Str(Key::kMenuQuiz), Str(Key::kMenuQuizHelp));
    ImGuiMCP::BeginDisabled(!Config::quiz.GetValue());
    constexpr Key kReveals[]{Key::kMenuRevealNever, Key::kMenuRevealWrong, Key::kMenuRevealMissed};
    Choice(Config::reveal, Str(Key::kMenuReveal), kReveals, Str(Key::kMenuRevealHelp));
    ImGuiMCP::EndDisabled();

    ImGuiMCP::SeparatorText(Str(Key::kMenuRecovery));
    Slider(Config::healthPercent, Str(Key::kMenuHealth), 0, 100, "%d%%", nullptr, Str(Key::kMenuHealthHelp));
    Toggle(Config::restoreStaminaMagicka, Str(Key::kMenuRefill), Str(Key::kMenuRefillHelp));
    Toggle(Config::ragdoll, Str(Key::kMenuRagdoll), Str(Key::kMenuRagdollHelp));
    Slider(Config::protectSeconds, Str(Key::kMenuProtection), 0.0f, Config::kMaxProtectSeconds,
           Str(Key::kMenuFormatSeconds), Str(Key::kMenuOff), Str(Key::kMenuProtectionHelp));
    Toggle(Config::ethereal, Str(Key::kMenuEthereal), Str(Key::kMenuEtherealHelp));

    ImGuiMCP::SeparatorText(Str(Key::kMenuEnemies));
    Slider(Config::pacifySeconds, Str(Key::kMenuCalmFor), 0.0f, Config::kMaxPacifySeconds, Str(Key::kMenuFormatSeconds),
           Str(Key::kMenuOff), Str(Key::kMenuCalmForHelp));
    Slider(Config::radius, Str(Key::kMenuCalmRadius), 0.0f, Config::kMaxRadius, Str(Key::kMenuFormatUnits),
           Str(Key::kMenuOff), Str(Key::kMenuCalmRadiusHelp));
    Toggle(Config::calmFollowers, Str(Key::kMenuCalmFollowers), Str(Key::kMenuCalmFollowersHelp));
    Slider(Config::enemyHealthPercent, Str(Key::kMenuHealEnemies), 0, 100, "%d%%", Str(Key::kMenuOff),
           Str(Key::kMenuHealEnemiesHelp));
    ImGuiMCP::BeginDisabled(Config::EnemyHealthPercent() <= 0.0f);
    Toggle(Config::restoreBossHealth, Str(Key::kMenuHealBosses), Str(Key::kMenuHealBossesHelp));
    ImGuiMCP::EndDisabled();

    ImGuiMCP::SeparatorText(Str(Key::kMenuGold));
    Slider(Config::goldPercent, Str(Key::kMenuGoldShare), 0.0f, Config::kMaxGoldPercent, "%.0f%%", Str(Key::kMenuNone),
           Str(Key::kMenuGoldShareHelp));
    ImGuiMCP::BeginDisabled(Config::GoldPercent() <= 0.0f);
    Toggle(Config::creaturesTakeGold, Str(Key::kMenuGoldCreatures), Str(Key::kMenuGoldCreaturesHelp));
    ImGuiMCP::EndDisabled();

    ImGuiMCP::SeparatorText(Str(Key::kMenuDragons));
    Slider(Config::soulsPerDeath, Str(Key::kMenuDragonSouls), 0, Config::kMaxSoulsPerDeath, "%d", Str(Key::kMenuOff),
           Str(Key::kMenuDragonSoulsHelp));

    ImGuiMCP::SeparatorText(Str(Key::kMenuFalls));
    constexpr Key kFallModes[]{Key::kMenuFallWhereYouLand, Key::kMenuFallSolidGround, Key::kMenuFallRealDeath};
    Choice(Config::fallMode, Str(Key::kMenuFallMode), kFallModes, Str(Key::kMenuFallModeHelp));

    ImGuiMCP::SeparatorText(Str(Key::kMenuStressAndFear));
    if (!DeathOfSkills::StressAndFear::Installed())
    {
        ImGuiMCP::TextWrapped("%s", Str(Key::kMenuStressMissing));
    }
    Slider(Config::stressPerDeath, Str(Key::kMenuStress), 0, 100, "%d", Str(Key::kMenuOff), Str(Key::kMenuStressHelp));

    ImGuiMCP::SeparatorText(Str(Key::kMenuDds));
    if (const auto inUse = DeathOfSkills::DeathDefiance::Priority(); inUse && *inUse != Config::Priority())
    {
        ImGuiMCP::TextColored(kWarningColor, "%s",
                              text.Fill(Key::kMenuPriorityPending, {{"n", std::to_string(*inUse)}}).c_str());
    }
    Slider(Config::priority, Str(Key::kMenuPriority), 0, Config::kMaxPriority, "%d", nullptr,
           Str(Key::kMenuPriorityHelp));

    ImGuiMCP::EndDisabled();

    ResetButton(kGeneralPage, kGeneralEntries);
}

void __stdcall RenderLoss()
{
    WriteWarning();

    const auto& text   = DeathOfSkills::Language::Text();
    const auto enabled = Config::enabled.GetValue();
    if (!enabled)
    {
        ImGuiMCP::TextWrapped("%s", Str(Key::kMenuTurnedOff));
    }

    ImGuiMCP::BeginDisabled(!enabled);

    ImGuiMCP::SeparatorText(Str(Key::kMenuLoss));
    Slider(Config::progressPercent, Str(Key::kMenuProgressLost), 0, Config::kMaxProgressPercent, "%d%%",
           Str(Key::kMenuNone), Str(Key::kMenuProgressLostHelp));
    // at 0% nothing is lost, levels included
    ImGuiMCP::BeginDisabled(Config::LossSettings().percent <= 0);
    Toggle(Config::loseLevels, Str(Key::kMenuLoseLevels), Str(Key::kMenuLoseLevelsHelp));
    ImGuiMCP::BeginDisabled(!Config::loseLevels.GetValue());
    Slider(Config::minimumLevel, Str(Key::kMenuLowestLevel), 0, Config::kMaxMinimumLevel, "%d", nullptr,
           Str(Key::kMenuLowestLevelHelp));
    ImGuiMCP::EndDisabled();
    ImGuiMCP::EndDisabled();
    Slider(Config::skillCount, Str(Key::kMenuSkillsHit), 0, Config::kMaxSkillCount, Str(Key::kMenuFormatHighest),
           Str(Key::kMenuNone), Str(Key::kMenuSkillsHitHelp));

    ImGuiMCP::SeparatorText(Str(Key::kMenuStreak));
    Slider(Config::streakMax, Str(Key::kMenuStreakMax), 0, Config::kMaxStreak, Str(Key::kMenuFormatTimes),
           Str(Key::kMenuOff), Str(Key::kMenuStreakMaxHelp));
    ImGuiMCP::BeginDisabled(!Config::StreakOn());
    ImGuiMCP::Text(
        "%s",
        text.Fill(Key::kMenuStreakDeaths, {{"n", std::to_string(DeathOfSkills::Recovery::StreakDeaths())}}).c_str());
    Toggle(Config::resetOnSleep, Str(Key::kMenuSleepEnds), nullptr);
    ImGuiMCP::BeginDisabled(!Config::resetOnSleep.GetValue());
    Slider(Config::minSleepHours, Str(Key::kMenuSleepHours), 0.0f, Config::kMaxSleepHours, Str(Key::kMenuFormatHours),
           Str(Key::kMenuAny), Str(Key::kMenuSleepHoursHelp));
    Slider(Config::sleepsNeeded, Str(Key::kMenuSleeps), 1, Config::kMaxSleeps, "%d", nullptr,
           Str(Key::kMenuSleepsHelp));
    ImGuiMCP::EndDisabled();
    Toggle(Config::resetOnCure, Str(Key::kMenuCureEnds), Str(Key::kMenuCureEndsHelp));
    ImGuiMCP::EndDisabled();

    if (ImGuiMCP::CollapsingHeader(Label(Key::kMenuSkills, "skills").c_str(), ImGuiMCP::ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGuiMCP::TextWrapped("%s", Str(Key::kMenuSkillsTicked));
        for (std::size_t i = 0; i < DeathOfSkills::SkillLoss::kSkillCount; ++i)
        {
            Toggle(Config::skills[i], DeathOfSkills::Skills::Name(i), nullptr);
        }
    }

    ImGuiMCP::EndDisabled();

    static const auto entries = LossEntries();
    ResetButton(kLossPage, entries);
}
} // namespace

void DeathOfSkills::UI::Register()
{
    // optional; without it the ini stays the only way in
    if (!GetMenuFrameworkModule())
    {
        logs::info("SKSE Menu Framework not found; in-game menu disabled");
        return;
    }

    for (const auto* name : kExports)
    {
        if (!GetMenuFrameworkFunction<FARPROC>(name))
        {
            logs::warn("SKSE Menu Framework lacks {}; in-game menu disabled", name);
            return;
        }
    }

    SKSEMenuFramework::SetSection(kSection);
    SKSEMenuFramework::AddSectionItem(kGeneralPage, RenderGeneral);
    SKSEMenuFramework::AddSectionItem(kLossPage, RenderLoss);
    logs::info("settings added to SKSE Menu Framework");
}
