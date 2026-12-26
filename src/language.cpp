#include "language.h"

#include "pch.h"

#include <iterator>

#include "death-story.h"

namespace
{
namespace Lore        = DeathOfSkills::Lore;
namespace Translation = DeathOfSkills::Translation;

constexpr auto kLoreFolder = "Data/SKSE/Plugins/DeathOfSkills/";

// set once and never freed, so a reader holding it can never see it go
std::atomic<const Translation::Table*> g_table{nullptr};
std::atomic<const Lore::File*> g_lore{nullptr};
std::atomic<const DeathOfSkills::Quiz::Decks*> g_quiz{nullptr};

std::string GameLanguage()
{
    const auto* setting = RE::GetINISetting("sLanguage:General");
    const auto* value   = setting && setting->GetType() == RE::Setting::Type::kString ? setting->GetString() : nullptr;
    return value && *value ? value : "ENGLISH";
}

std::optional<std::string> ReadFile(const std::string& a_path)
{
    std::ifstream file{a_path, std::ios::binary};
    if (!file)
    {
        return std::nullopt;
    }
    return std::string{std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
}

void LoadText(const std::string& a_language)
{
    const auto path  = std::format("Data/Interface/Translations/DeathOfSkills_{}.txt", a_language);
    const auto bytes = ReadFile(path);
    if (!bytes)
    {
        logs::info("no {} translation found, so the text is English", a_language);
        return;
    }

    auto parsed = Translation::Parse(*bytes, Translation::RuleFor(a_language));
    logs::info("{} translation: {} of {} keys", a_language, parsed.report.loaded, Translation::kKeyCount);
    for (const auto& key : parsed.report.unknown)
    {
        logs::warn("translation key {} is not one this version has", key);
    }
    for (const auto& key : parsed.report.rejected)
    {
        logs::warn("translation of {} would break the text, so it stays English", key);
    }

    g_table.store(new Translation::Table{std::move(parsed.table)});
}

// DeathOfSkills_<a_kind>_<a_name>.txt, read as sections: the lore and the quiz both
std::optional<Lore::File> ReadSections(std::string_view a_kind, std::string_view a_name)
{
    const auto bytes = ReadFile(std::format("{}DeathOfSkills_{}_{}.txt", kLoreFolder, a_kind, a_name));
    if (!bytes)
    {
        return std::nullopt;
    }
    return Lore::Parse(*bytes);
}

void LoadLore(const std::string& a_language)
{
    auto lore = ReadSections("Lore", a_language).value_or(Lore::File{});
    // a pool the translation lacks is told in English rather than not at all
    if (a_language != "ENGLISH")
    {
        if (const auto english = ReadSections("Lore", "ENGLISH"))
        {
            Lore::Fallback(lore, *english);
        }
    }
    if (const auto custom = ReadSections("Lore", "custom"))
    {
        logs::info("DeathOfSkills_Lore_custom.txt replaces {} sections", custom->sections.size());
        Lore::Overlay(lore, *custom);
    }

    for (const auto& dropped : Lore::Check(lore, DeathOfSkills::DeathStory::RuleFor))
    {
        if (dropped.line.empty())
        {
            logs::warn("lore section [{}] {}", dropped.section, dropped.reason);
        }
        else
        {
            logs::warn("lore line in [{}] {}, so it is left out: {}", dropped.section, dropped.reason, dropped.line);
        }
    }

    std::size_t lines{0};
    for (const auto& [name, pool] : lore.sections)
    {
        lines += pool.size();
    }
    if (lines == 0)
    {
        logs::warn("no lore found in {}, so deaths show the short message in the corner", kLoreFolder);
    }
    else
    {
        logs::info("lore: {} lines in {} sections", lines, lore.sections.size());
    }
    g_lore.store(new Lore::File{std::move(lore)});
}

void LoadQuiz(const std::string& a_language)
{
    auto file = ReadSections("Quiz", a_language).value_or(Lore::File{});
    if (a_language != "ENGLISH")
    {
        if (const auto english = ReadSections("Quiz", "ENGLISH"))
        {
            Lore::Fallback(file, *english);
        }
    }
    if (const auto custom = ReadSections("Quiz", "custom"))
    {
        logs::info("DeathOfSkills_Quiz_custom.txt replaces {} sections", custom->sections.size());
        Lore::Overlay(file, *custom);
    }

    std::vector<DeathOfSkills::Quiz::Problem> problems;
    auto decks = DeathOfSkills::Quiz::Build(file, problems);
    for (const auto& problem : problems)
    {
        if (problem.line.empty())
        {
            logs::warn("quiz section [{}] {}", problem.section, problem.reason);
        }
        else
        {
            logs::warn("question in [{}] {}, so it is left out: {}", problem.section, problem.reason, problem.line);
        }
    }

    std::size_t questions{0};
    for (const auto& deck : decks.decks)
    {
        questions += deck.size();
    }
    logs::info("quiz: {} questions", questions);
    g_quiz.store(new DeathOfSkills::Quiz::Decks{std::move(decks)});
}
} // namespace

void DeathOfSkills::Language::Load()
{
    if (g_table.load() || g_lore.load())
    {
        return;
    }

    const auto language = GameLanguage();
    LoadText(language);
    LoadLore(language);
    LoadQuiz(language);
}

const DeathOfSkills::Translation::Table& DeathOfSkills::Language::Text()
{
    const auto* table = g_table.load();
    return table ? *table : Translation::Defaults();
}

const DeathOfSkills::Quiz::Decks& DeathOfSkills::Language::Quiz()
{
    static const Quiz::Decks empty;
    const auto* decks = g_quiz.load();
    return decks ? *decks : empty;
}

const DeathOfSkills::Lore::File& DeathOfSkills::Language::Lore()
{
    static const Lore::File empty;
    const auto* lore = g_lore.load();
    return lore ? *lore : empty;
}
