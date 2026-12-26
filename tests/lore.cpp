#include "lore.h"

#include <doctest/doctest.h>

namespace
{
using namespace DeathOfSkills::Lore;

using Lines = std::vector<std::string>;

std::string Utf16(std::u16string_view a_text)
{
    std::string bytes{"\xFF\xFE"};
    for (const auto unit : a_text)
    {
        bytes += static_cast<char>(unit & 0xFF);
        bytes += static_cast<char>(unit >> 8);
    }
    return bytes;
}

std::optional<Rule> Rules(std::string_view a_section)
{
    if (a_section == "Pool")
    {
        return Rule{{"name"}, 10};
    }
    return std::nullopt;
}
} // namespace

TEST_CASE("a lore file is sections of lines; comments, blank lines and lines before any section are left out")
{
    const auto file = Parse("; a comment\nbefore any section\n[Pool]\nOne.\n\n  Two.  \r\n; not a line\n[ Other ]\n"
                            "Three\\nFour\n");
    REQUIRE(file.Find("Pool"));
    CHECK(*file.Find("Pool") == Lines{"One.", "Two."});
    REQUIRE(file.Find("Other"));
    CHECK(*file.Find("Other") == Lines{"Three\nFour"});
    CHECK_FALSE(file.Find("Missing"));
}

TEST_CASE("a section named twice adds to one pool, and an empty one counts as missing")
{
    const auto file = Parse("[Pool]\nOne.\n[Empty]\n[Pool]\nTwo.\n");
    CHECK(*file.Find("Pool") == Lines{"One.", "Two."});
    CHECK_FALSE(file.Find("Empty"));
}

TEST_CASE("UTF-8 with a BOM and UTF-16 read the same as plain UTF-8")
{
    const auto plain = Parse("[Pool]\nOne.\n");
    CHECK(Parse("\xEF\xBB\xBF[Pool]\nOne.\n").sections == plain.sections);
    CHECK(Parse(Utf16(u"[Pool]\r\nOne.\r\n")).sections == plain.sections);
}

TEST_CASE("a custom file replaces whole sections and adds new ones")
{
    auto base = Parse("[Pool]\nOne.\nTwo.\n[Kept]\nStays.\n");
    Overlay(base, Parse("[Pool]\nMine.\n[New]\nAdded.\n"));
    CHECK(*base.Find("Pool") == Lines{"Mine."});
    CHECK(*base.Find("Kept") == Lines{"Stays."});
    CHECK(*base.Find("New") == Lines{"Added."});
}

TEST_CASE("a translation falls back on English for the sections it lacks or leaves empty")
{
    auto translated = Parse("[Pool]\nEins.\n[Empty]\n");
    Fallback(translated, Parse("[Pool]\nOne.\n[Empty]\nFilled.\n[Missing]\nAlso.\n"));
    CHECK(*translated.Find("Pool") == Lines{"Eins."});
    CHECK(*translated.Find("Empty") == Lines{"Filled."});
    CHECK(*translated.Find("Missing") == Lines{"Also."});
}

TEST_CASE("a line using a placeholder its section lacks, or longer than it allows, is dropped and reported")
{
    auto file          = Parse("[Pool]\nHi {name}.\nHi {other}.\nFar too long a line.\n[Unknown]\nKept.\n");
    const auto dropped = Check(file, Rules);
    CHECK(*file.Find("Pool") == Lines{"Hi {name}."});
    // a section this version does not know is reported, not emptied
    CHECK(*file.Find("Unknown") == Lines{"Kept."});
    REQUIRE(dropped.size() == 3);
    CHECK(dropped[0].line == "Hi {other}.");
    CHECK(dropped[1].line == "Far too long a line.");
    CHECK(dropped[2].section == "Unknown");
    CHECK(dropped[2].line.empty());
}

TEST_CASE("characters are counted as the player sees them, not as bytes")
{
    CHECK(Characters("abc") == 3);
    // U+00E9 is two bytes, U+0416 two, U+1F600 four
    CHECK(Characters("caf\xC3\xA9") == 4);
    CHECK(Characters("\xD0\x96\xF0\x9F\x98\x80") == 2);
}
