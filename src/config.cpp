#include "config.h"

#include "ini-overrides.h"

namespace
{
constexpr auto kBaseFile   = "Data/SKSE/Plugins/DeathOfSkills.ini";
constexpr auto kUserFile   = "Data/SKSE/Plugins/DeathOfSkills_custom.ini";
constexpr auto kBackupFile = "Data/SKSE/Plugins/DeathOfSkills_custom.ini.bak";

// set once the custom ini has been copied to its backup this session
bool g_backedUp{false};
} // namespace

void DeathOfSkills::Config::Load()
{
    auto* store = REX::FIniSettingStore::GetSingleton();
    store->Init(kBaseFile, kUserFile);
    store->Load();
}

bool DeathOfSkills::Config::Persist(std::span<Entry* const> a_entries)
{
    std::vector<IniOverrides::Override> overrides;
    overrides.reserve(a_entries.size());
    for (const auto* entry : a_entries)
    {
        overrides.push_back({entry->section, entry->key, entry->Override()});
    }

    std::error_code ec;
    const auto existed = std::filesystem::exists(kUserFile, ec);
    if (ec)
    {
        logs::error("could not check {}", kUserFile);
        return false;
    }

    std::string text;
    if (existed)
    {
        std::ifstream in{kUserFile, std::ios::binary};
        if (!in)
        {
            logs::error("could not read {}", kUserFile);
            return false;
        }
        const auto size = std::filesystem::file_size(kUserFile, ec);
        text.resize(ec ? 0 : size);
        if (ec || !in.read(text.data(), static_cast<std::streamsize>(text.size())))
        {
            logs::error("could not read {}", kUserFile);
            return false;
        }
    }

    const auto updated = IniOverrides::Apply(text, overrides);
    if (!updated)
    {
        logs::error("could not parse {}; leaving it alone", kUserFile);
        return false;
    }

    // nothing to keep and no file before, so do not leave an empty one behind
    if (!existed && updated->empty())
    {
        return true;
    }

    // the rewrite drops what SimpleIni cannot read, so keep the file as it was before the first edit
    if (existed && !g_backedUp)
    {
        if (std::filesystem::copy_file(kUserFile, kBackupFile, std::filesystem::copy_options::overwrite_existing, ec))
        {
            g_backedUp = true;
        }
        else
        {
            logs::warn("could not back up {}", kUserFile);
        }
    }

    std::ofstream out{kUserFile, std::ios::binary | std::ios::trunc};
    out << *updated;
    out.flush();
    if (!out)
    {
        logs::error("could not write {}", kUserFile);
        return false;
    }

    return true;
}

bool DeathOfSkills::Config::Persist(Entry& a_entry)
{
    Entry* const entries[]{&a_entry};
    return Persist(entries);
}

DeathOfSkills::SkillLoss::Settings DeathOfSkills::Config::LossSettings()
{
    SkillLoss::Settings settings;
    settings.percent    = std::clamp(progressPercent.GetValue(), 0, kMaxProgressPercent);
    settings.count      = std::clamp(skillCount.GetValue(), 0, kMaxSkillCount);
    settings.loseLevels = loseLevels.GetValue();
    settings.floor      = std::clamp(minimumLevel.GetValue(), 0, kMaxMinimumLevel);
    return settings;
}

float DeathOfSkills::Config::HealthPercent()
{
    return static_cast<float>(std::clamp(healthPercent.GetValue(), 0, 100));
}

float DeathOfSkills::Config::EnemyHealthPercent()
{
    return static_cast<float>(std::clamp(enemyHealthPercent.GetValue(), 0, 100));
}

float DeathOfSkills::Config::ProtectSeconds()
{
    return std::clamp(protectSeconds.GetValue(), 0.0f, kMaxProtectSeconds);
}

float DeathOfSkills::Config::PacifySeconds()
{
    return std::clamp(pacifySeconds.GetValue(), 0.0f, kMaxPacifySeconds);
}

float DeathOfSkills::Config::Radius()
{
    return std::clamp(radius.GetValue(), 0.0f, kMaxRadius);
}

float DeathOfSkills::Config::MinSleepHours()
{
    return std::clamp(minSleepHours.GetValue(), 0.0f, kMaxSleepHours);
}

std::int32_t DeathOfSkills::Config::SleepsNeeded()
{
    return std::clamp(sleepsNeeded.GetValue(), 1, kMaxSleeps);
}

float DeathOfSkills::Config::StressPerDeath()
{
    return static_cast<float>(std::clamp(stressPerDeath.GetValue(), 0, 100));
}

float DeathOfSkills::Config::GoldPercent()
{
    return std::clamp(goldPercent.GetValue(), 0.0f, kMaxGoldPercent);
}

std::int32_t DeathOfSkills::Config::Reveal()
{
    return std::clamp(reveal.GetValue(), 0, 2);
}

std::int32_t DeathOfSkills::Config::SoulsPerDeath()
{
    return std::clamp(soulsPerDeath.GetValue(), 0, kMaxSoulsPerDeath);
}

std::int32_t DeathOfSkills::Config::StreakMax()
{
    return std::clamp(streakMax.GetValue(), 0, kMaxStreak);
}

bool DeathOfSkills::Config::StreakOn()
{
    return StreakMax() > 1;
}

std::int32_t DeathOfSkills::Config::Priority()
{
    return std::clamp(priority.GetValue(), 0, kMaxPriority);
}

std::optional<DeathOfSkills::DeathStory::Patron> DeathOfSkills::Config::DefaultPatron()
{
    return DeathStory::FromIndex(patron.GetValue());
}

DeathOfSkills::DeathStory::Rules DeathOfSkills::Config::FirstDeathRules()
{
    const auto loss = LossSettings();
    DeathStory::Rules rules;
    rules.skillCount   = SkillLoss::Percent(loss) > 0 ? (std::max)(loss.count, 0) : 0;
    rules.skillsTicked = SkillsTicked();
    if (rules.skillsTicked == 0)
    {
        rules.skillCount = 0;
    }
    rules.loseLevels = loss.loseLevels;
    if (GoldPercent() > 0.0f)
    {
        rules.goldPercent = GoldPercent();
    }
    rules.calm     = PacifySeconds() > 0.0f && Radius() > 0.0f;
    rules.fallBack = FallMode() == Falls::Mode::kSolidGround;
    return rules;
}

std::size_t DeathOfSkills::Config::SkillsTicked()
{
    return static_cast<std::size_t>(
        std::ranges::count_if(skills, [](const Bool& a_skill) { return a_skill.GetValue(); }));
}

DeathOfSkills::Falls::Mode DeathOfSkills::Config::FallMode()
{
    return static_cast<Falls::Mode>(std::clamp(fallMode.GetValue(), 0, 2));
}
