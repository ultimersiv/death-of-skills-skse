#pragma once

#include "death-story.h"
#include "fall-tracker.h"
#include "skill-loss.h"

namespace DeathOfSkills::Config
{
// what the custom ini needs to know about a setting
class Entry
{
  public:
    Entry(const char* a_section, const char* a_key)
        : section(a_section),
          key(a_key)
    {
    }

    virtual ~Entry() = default;

    // nullopt when the value matches the base ini, so the key is dropped
    virtual std::optional<std::string> Override() const = 0;
    virtual void Reset()                                = 0;

    const char* section;
    const char* key;
};

// REX keeps section and key private, so they are kept again here
template <class T>
class Setting : public REX::TIniSetting<T>, public Entry
{
  public:
    Setting(const char* a_section, const char* a_key, T a_default)
        : REX::TIniSetting<T>(a_section, a_key, a_default),
          Entry(a_section, a_key)
    {
    }

    std::optional<std::string> Override() const override
    {
        const auto value = this->GetValue();
        if (value == this->GetValueDefault())
        {
            return std::nullopt;
        }

        // spelled the way REX writes them, so a saved file reads back the same
        if constexpr (std::is_same_v<T, bool>)
        {
            return value ? "true" : "false";
        }
        else if constexpr (std::is_floating_point_v<T>)
        {
            return std::format("{}", value);
        }
        else if constexpr (std::is_same_v<T, std::string>)
        {
            return value;
        }
        else
        {
            return std::to_string(value);
        }
    }

    void Reset() override { this->SetValue(this->GetValueDefault()); }
};

using Bool = Setting<bool>;
using I32  = Setting<std::int32_t>;
using F32  = Setting<float>;
using Str  = Setting<std::string>;

inline constexpr std::int32_t kMaxProgressPercent{SkillLoss::kMaxPercent};
inline constexpr std::int32_t kMaxSkillCount{static_cast<std::int32_t>(SkillLoss::kSkillCount)};
inline constexpr std::int32_t kMaxMinimumLevel{100};
inline constexpr std::int32_t kMaxStreak{10};
inline constexpr float kMaxSleepHours{24.0f};
inline constexpr std::int32_t kMaxSleeps{10};
inline constexpr float kMaxProtectSeconds{60.0f};
inline constexpr float kMaxPacifySeconds{300.0f};
inline constexpr float kMaxRadius{16384.0f};
inline constexpr float kMaxGoldPercent{100.0f};
inline constexpr std::int32_t kMaxSoulsPerDeath{10};
inline constexpr std::int32_t kMaxPriority{1000};

void Load();

// writes the overrides to the custom ini in one go; false when it could not
bool Persist(std::span<Entry* const> a_entries);
bool Persist(Entry& a_entry);

inline Bool enabled{"General", "bEnabled", true};
inline I32 priority{"General", "iPriority", 1}; // read once, when registering with Death Defiance System

inline Bool notify{"Notification", "bEnabled", true};

inline Bool popup{"Popup", "bEnabled", true};

inline Bool quiz{"Quiz", "bEnabled", true};
inline I32 reveal{"Quiz", "iReveal", 2}; // 0 never, 1 after a wrong answer, 2 also after accepting

inline Bool firstDeath{"FirstDeath", "bEnabled", true};
inline I32 patron{"FirstDeath", "iPatron",
                  -1}; // -1 ask on the first death, 0 Akatosh, 1 Arkay, 2 Tsun, 3 Hermaeus Mora, 4 Sanguine

inline I32 progressPercent{"Loss", "iProgressPercent", 50}; // of a full bar; zero turns the loss off
inline I32 skillCount{"Loss", "iSkillCount", 3};            // zero turns the loss off
inline Bool loseLevels{"Loss", "bLoseLevels", true};        // an empty bar loses a level
inline I32 minimumLevel{"Loss", "iMinimumLevel", 5};        // no skill drops below this level

inline I32 streakMax{"Streak", "iMax", 5};                  // 0 or 1 turns the streak off
inline Bool resetOnSleep{"Streak", "bResetOnSleep", true};
inline F32 minSleepHours{"Streak", "fMinSleepHours", 6.0f};
inline I32 sleepsNeeded{"Streak", "iSleeps", 1}; // full sleeps after the last death; at least 1
inline Bool resetOnCure{"Streak", "bResetOnCure", true};

// in actor value order
inline Bool skills[SkillLoss::kSkillCount]{
    {"Skills", "bOneHanded", true},  {"Skills", "bTwoHanded", true},   {"Skills", "bArchery", true},
    {"Skills", "bBlock", true},      {"Skills", "bSmithing", true},    {"Skills", "bHeavyArmor", true},
    {"Skills", "bLightArmor", true}, {"Skills", "bPickpocket", true},  {"Skills", "bLockpicking", true},
    {"Skills", "bSneak", true},      {"Skills", "bAlchemy", true},     {"Skills", "bSpeech", true},
    {"Skills", "bAlteration", true}, {"Skills", "bConjuration", true}, {"Skills", "bDestruction", true},
    {"Skills", "bIllusion", true},   {"Skills", "bRestoration", true}, {"Skills", "bEnchanting", true},
};

inline I32 healthPercent{"Recovery", "iHealthPercent", 100};
inline Bool restoreStaminaMagicka{"Recovery", "bRestoreStaminaMagicka", false};
inline Bool ragdoll{"Recovery", "bRagdoll", true};
inline F32 protectSeconds{"Recovery", "fProtectSeconds", 10.0f};
inline Bool ethereal{"Recovery", "bEthereal", true};

inline F32 pacifySeconds{"Enemies", "fCalmSeconds", 30.0f};
inline F32 radius{"Enemies", "fRadius", 4096.0f};
inline Bool calmFollowers{"Enemies", "bCalmFollowers", true};
inline I32 enemyHealthPercent{"Enemies", "iHealthPercent", 90};        // zero turns it off, stamina and magicka too
inline Bool restoreBossHealth{"Enemies", "bRestoreBossHealth", false}; // dragons and bosses heal too

inline F32 goldPercent{"Gold", "fPercent", 5.0f};
inline Bool creaturesTakeGold{"Gold", "bCreaturesTakeIt", false}; // animals, monsters and dragons, not only people

inline I32 soulsPerDeath{"Dragons", "iSoulsPerDeath", 1};

inline I32 fallMode{"Falls", "iMode", 1}; // 0 where you land, 1 back to solid ground, 2 real death

inline I32 stressPerDeath{"StressAndFear", "iStressPerDeath", 10}; // zero turns it off

// the settings as they stand now, clamped to what the menu allows
SkillLoss::Settings LossSettings();
float HealthPercent();
float EnemyHealthPercent();
float ProtectSeconds();
float PacifySeconds();
float Radius();
float MinSleepHours();
std::int32_t SleepsNeeded();
float StressPerDeath();
float GoldPercent();
std::int32_t Reveal();
std::int32_t SoulsPerDeath();
std::int32_t StreakMax();
// a streak that can never multiply is no streak, so deaths are not even counted
bool StreakOn();
std::int32_t Priority();
Falls::Mode FallMode();
// the patron the ini picks, nullopt when the first death asks
std::optional<DeathStory::Patron> DefaultPatron();
DeathStory::Rules FirstDeathRules();
// skills set to lose progress or levels under [Skills]
std::size_t SkillsTicked();
} // namespace DeathOfSkills::Config
