#include "ini-overrides.h"

#include <SimpleIni.h>
#include <doctest/doctest.h>
#include <optional>
#include <string>
#include <vector>

namespace
{
using DeathOfSkills::IniOverrides::Apply;
using DeathOfSkills::IniOverrides::Override;

// loads text the way the plugin does, so checks compare values rather than formatting
struct Parsed
{
    explicit Parsed(const std::string& a_text)
    {
        file.SetUnicode(true);
        file.SetQuotes(true);
        REQUIRE(file.LoadData(a_text) >= 0);
    }

    std::optional<std::string> Value(const char* a_section, const char* a_key) const
    {
        const char* value = file.GetValue(a_section, a_key);
        return value ? std::optional<std::string>{value} : std::nullopt;
    }

    bool HasSection(const char* a_section) const { return file.GetSection(a_section) != nullptr; }

    int Keys(const char* a_section) const { return file.GetSectionSize(a_section); }

    CSimpleIniA file;
};

std::string Run(const std::string& a_text, const std::vector<Override>& a_overrides)
{
    const auto result = Apply(a_text, a_overrides);
    REQUIRE(result.has_value());
    return *result;
}
} // namespace

TEST_CASE("set adds a key and its section to empty text")
{
    const Parsed ini{Run("", {{"Loss", "iPoints", "2"}})};
    CHECK(ini.Value("Loss", "iPoints") == "2");
}

TEST_CASE("set replaces a key and keeps its neighbours")
{
    const Parsed ini{Run("[Skills]\nbSneak = false\nbBlock = false\n", {{"Skills", "bSneak", "true"}})};
    CHECK(ini.Value("Skills", "bSneak") == "true");
    CHECK(ini.Value("Skills", "bBlock") == "false");
    CHECK(ini.Keys("Skills") == 2);
}

TEST_CASE("delete removes a key and keeps its neighbours")
{
    const Parsed ini{Run("[Skills]\nbSneak = false\nbBlock = false\n", {{"Skills", "bSneak", std::nullopt}})};
    CHECK_FALSE(ini.Value("Skills", "bSneak").has_value());
    CHECK(ini.Value("Skills", "bBlock") == "false");
}

TEST_CASE("deleting the last key drops the section")
{
    const Parsed ini{
        Run("[Streak]\nbEnabled = false\n[Skills]\nbBlock = false\n", {{"Streak", "bEnabled", std::nullopt}})};
    CHECK_FALSE(ini.HasSection("Streak"));
    CHECK(ini.Value("Skills", "bBlock") == "false");
}

TEST_CASE("deleting a missing key changes nothing")
{
    const Parsed ini{
        Run("[Skills]\nbBlock = false\n", {{"Skills", "bSneak", std::nullopt}, {"Streak", "bEnabled", std::nullopt}})};
    CHECK(ini.Keys("Skills") == 1);
    CHECK(ini.Value("Skills", "bBlock") == "false");
    CHECK_FALSE(ini.HasSection("Streak"));
}

TEST_CASE("full-line comments on untouched keys survive")
{
    const auto text =
        Run("[Skills]\n; keep sneak safe\nbSneak = false\nbBlock = false\n", {{"Skills", "bBlock", "true"}});
    CHECK(text.find("; keep sneak safe") != std::string::npos);
    CHECK(Parsed{text}.Value("Skills", "bBlock") == "true");
}

TEST_CASE("a batch applies every set and delete")
{
    const Parsed ini{
        Run("[Streak]\nbEnabled = false\n[Skills]\nbSneak = false\n",
            {{"Streak", "bEnabled", std::nullopt}, {"Skills", "bBlock", "false"}, {"Skills", "bSneak", std::nullopt}})};
    CHECK_FALSE(ini.HasSection("Streak"));
    CHECK(ini.Value("Skills", "bBlock") == "false");
    CHECK_FALSE(ini.Value("Skills", "bSneak").has_value());
}

TEST_CASE("deletes on empty text leave it empty")
{
    CHECK(Run("", {{"Streak", "bEnabled", std::nullopt}}).empty());
}

TEST_CASE("a trailing note stays on an untouched key and goes with a rewritten one")
{
    const auto text = Run("[Recovery]\nbEthereal = false   # not while testing\nbRagdoll = false # off\n",
                          {{"Recovery", "bEthereal", "true"}});
    const Parsed ini{text};
    CHECK(ini.Value("Recovery", "bEthereal") == "true");
    CHECK(ini.Value("Recovery", "bRagdoll") == "false # off");
    CHECK(text.find("not while testing") == std::string::npos);
}

TEST_CASE("keys match regardless of case, so no duplicate is added")
{
    const Parsed ini{Run("[skills]\nbsneak = true\n", {{"Skills", "bSneak", "false"}})};
    CHECK(ini.Keys("Skills") == 1);
    CHECK(ini.Value("Skills", "bSneak") == "false");
}

TEST_CASE("a UTF-8 byte order mark is read through")
{
    const Parsed ini{Run("\xEF\xBB\xBF[Skills]\nbSneak = false\n", {{"Skills", "bBlock", "false"}})};
    CHECK(ini.Keys("Skills") == 2);
    CHECK(ini.Value("Skills", "bSneak") == "false");
    CHECK(ini.Value("Skills", "bBlock") == "false");
}

TEST_CASE("text with a NUL byte, as a UTF-16 file reads, is refused")
{
    const std::string utf16{"[\0S\0]\0", 6};
    CHECK_FALSE(Apply(utf16, std::vector<Override>{}).has_value());
}
