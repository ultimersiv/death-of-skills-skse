#include "translation.h"

#include <algorithm>
#include <doctest/doctest.h>
#include <fstream>
#include <iterator>
#include <set>
#include <string>

namespace
{
using namespace DeathOfSkills::Translation;

// little-endian bytes behind a BOM, as the game and xTranslator write translation files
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

std::string ReadFile(const char* a_path)
{
    std::ifstream file{a_path, std::ios::binary};
    return {std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
}
} // namespace

TEST_CASE("the built-in table is English, with a unique prefixed name for every key")
{
    CHECK(Defaults().Get(Key::kDeathNoSkillLost) == "No progress lost");
    CHECK(Defaults().Rule() == PluralRule::kOneOther);

    std::set<std::string_view> names;
    for (std::size_t i = 0; i < kKeyCount; ++i)
    {
        const auto key = static_cast<Key>(i);
        CHECK(Name(key).starts_with("$DeathOfSkills_"));
        CHECK(names.insert(Name(key)).second);
        CHECK(Find(Name(key)) == key);
        CHECK(Valid(key, English(key)));
    }
    CHECK_FALSE(Find("$DeathOfSkills_Nothing"));
}

TEST_CASE("fill replaces the placeholders given, in the order the text has them")
{
    auto table = Defaults();
    CHECK(table.Fill(Key::kDeathGoldTaken, {{"taker", "Bandit"}, {"amount", "5"}, {"item", "gold"}}) ==
          "Bandit took 5 gold");

    table.Set(Key::kDeathGoldTaken, "{item}{nope} {taker}{");
    CHECK(table.Fill(Key::kDeathGoldTaken, {{"taker", "Bandit"}, {"amount", "5"}, {"item", "gold"}}) ==
          "gold{nope} Bandit{");
    CHECK(table.Fill(Key::kDeathNoSkillLost) == "No progress lost");
}

TEST_CASE("plural forms follow the language's rule")
{
    CHECK(FormIndex(PluralRule::kOneOther, 1) == 0);
    CHECK(FormIndex(PluralRule::kOneOther, 0) == 1);
    CHECK(FormIndex(PluralRule::kOneOther, 2) == 1);
    CHECK(FormIndex(PluralRule::kOneOther, 1.5) == 1);

    CHECK(FormIndex(PluralRule::kFrench, 0) == 0);
    CHECK(FormIndex(PluralRule::kFrench, 1) == 0);
    CHECK(FormIndex(PluralRule::kFrench, 1.5) == 0);
    CHECK(FormIndex(PluralRule::kFrench, 2) == 1);

    CHECK(FormIndex(PluralRule::kEastSlavic, 1) == 0);
    CHECK(FormIndex(PluralRule::kEastSlavic, 2) == 1);
    CHECK(FormIndex(PluralRule::kEastSlavic, 4) == 1);
    CHECK(FormIndex(PluralRule::kEastSlavic, 5) == 2);
    CHECK(FormIndex(PluralRule::kEastSlavic, 11) == 2);
    CHECK(FormIndex(PluralRule::kEastSlavic, 12) == 2);
    CHECK(FormIndex(PluralRule::kEastSlavic, 21) == 0);
    CHECK(FormIndex(PluralRule::kEastSlavic, 22) == 1);
    CHECK(FormIndex(PluralRule::kEastSlavic, 111) == 2);
    CHECK(FormIndex(PluralRule::kEastSlavic, 1.5) == 1);

    CHECK(FormIndex(PluralRule::kPolish, 1) == 0);
    CHECK(FormIndex(PluralRule::kPolish, 2) == 1);
    CHECK(FormIndex(PluralRule::kPolish, 5) == 2);
    CHECK(FormIndex(PluralRule::kPolish, 12) == 2);
    CHECK(FormIndex(PluralRule::kPolish, 21) == 2);
    CHECK(FormIndex(PluralRule::kPolish, 22) == 1);
    CHECK(FormIndex(PluralRule::kPolish, 1.5) == 1);

    CHECK(FormIndex(PluralRule::kCzech, 1) == 0);
    CHECK(FormIndex(PluralRule::kCzech, 3) == 1);
    CHECK(FormIndex(PluralRule::kCzech, 5) == 2);
    CHECK(FormIndex(PluralRule::kCzech, 22) == 2);
    CHECK(FormIndex(PluralRule::kCzech, 1.5) == 1);

    CHECK(FormIndex(PluralRule::kNone, 1) == 0);
    CHECK(FormIndex(PluralRule::kNone, 5) == 0);
}

TEST_CASE("a plural fills its count, and too few forms fall back on the last one")
{
    CHECK(Defaults().Plural(Key::kLoreHours, 1) == "1 hour");
    CHECK(Defaults().Plural(Key::kLoreHours, 6) == "6 hours");
    CHECK(Defaults().Plural(Key::kLoreHours, 1.5) == "1.5 hours");
    CHECK(Defaults().Plural(Key::kLoreWhoHighest, 3) == "your 3 greatest skills");

    auto table = Defaults();
    table.SetRule(PluralRule::kEastSlavic);
    table.Set(Key::kLoreHours, "{n} chas|{n} chasa");
    CHECK(table.Plural(Key::kLoreHours, 5) == "5 chasa");
    table.Set(Key::kLoreHours, "{n} h");
    CHECK(table.Plural(Key::kLoreHours, 5) == "5 h");
}

TEST_CASE("the rule comes from the game's language, or from its name in a file")
{
    CHECK(RuleFor("ENGLISH") == PluralRule::kOneOther);
    CHECK(RuleFor("RUSSIAN") == PluralRule::kEastSlavic);
    CHECK(RuleFor("polish") == PluralRule::kPolish);
    CHECK(RuleFor("CZECH") == PluralRule::kCzech);
    CHECK(RuleFor("FRENCH") == PluralRule::kFrench);
    CHECK(RuleFor("JAPANESE") == PluralRule::kNone);
    CHECK(RuleFor("KLINGON") == PluralRule::kOneOther);

    CHECK(ParseRule(" East-Slavic ") == PluralRule::kEastSlavic);
    CHECK(ParseRule("none") == PluralRule::kNone);
    CHECK_FALSE(ParseRule("slavic"));
}

TEST_CASE("numbers print as the text printed them")
{
    CHECK(Number(6.0) == "6");
    CHECK(Number(1.5) == "1.5");
    CHECK(Number(5.0f) == "5");
    CHECK(Number(0.1f) == "0.1");
    CHECK(Number(1000000.0) == "1000000");
}

TEST_CASE("files decode from UTF-16 LE and from UTF-8")
{
    // U+0416 is two bytes in UTF-8, U+1F600 four
    const std::string utf8{"$A\t\xD0\x96 \xF0\x9F\x98\x80"};
    CHECK(Decode(Utf16(u"$A\t\u0416 \U0001F600")) == utf8);
    CHECK(Decode("\xEF\xBB\xBF$A") == "$A");
    CHECK(Decode("$A") == "$A");
    // a lone surrogate becomes the replacement character
    CHECK(Decode(std::string{"\xFF\xFE\x00\xD8\x41\x00", 6}) == "\xEF\xBF\xBD"
                                                                "A");
}

TEST_CASE("a file replaces the keys it has and leaves the rest English")
{
    const auto parsed = Parse(Utf16(u"comment line\r\n"
                                    u"$DeathOfSkills_DeathNoSkillLost\tNichts verloren.\r\n"
                                    u"$DeathOfSkills_DeathStreak\tfirst\r\n"
                                    u"$DeathOfSkills_DeathStreak\tSerie {n}.\r\n"
                                    u"$DeathOfSkills_NotifyStreakOver\t\r\n"
                                    u"$DeathOfSkills_NotifyNeedsDds\tOne.\\nTwo\twith a tab.\r\n"
                                    u"$DeathOfSkills_Gone\tOld key.\r\n"
                                    u"$DeathOfSkills_DeathSkillList\t{list} {oops}\r\n"
                                    u"$DeathOfSkills_MenuFormatSeconds\t%s s\r\n"
                                    u"$DeathOfSkills_MenuFormatHours\t%.1f ch\r\n"
                                    u"no tab here\r\n"),
                              PluralRule::kOneOther);

    const auto& table = parsed.table;
    CHECK(table.Get(Key::kDeathNoSkillLost) == "Nichts verloren.");
    CHECK(table.Fill(Key::kDeathStreak, {{"n", "2"}}) == "Serie 2.");
    CHECK(table.Get(Key::kNotifyStreakOver) == English(Key::kNotifyStreakOver));
    CHECK(table.Get(Key::kNotifyNeedsDds) == "One.\nTwo\twith a tab.");
    CHECK(table.Get(Key::kDeathSkillList) == English(Key::kDeathSkillList));
    CHECK(table.Get(Key::kMenuFormatSeconds) == English(Key::kMenuFormatSeconds));
    CHECK(table.Get(Key::kMenuFormatHours) == "%.1f ch");
    CHECK(table.Get(Key::kLoreAmountHalf) == English(Key::kLoreAmountHalf));

    CHECK(parsed.report.loaded == 4);
    CHECK(parsed.report.unknown == std::vector<std::string>{"$DeathOfSkills_Gone"});
    CHECK(parsed.report.rejected ==
          std::vector<std::string>{"$DeathOfSkills_DeathSkillList", "$DeathOfSkills_MenuFormatSeconds"});
}

TEST_CASE("a file may name its own plural rule")
{
    const auto bytes  = std::string{"$DeathOfSkills_Plural\tczech\n$DeathOfSkills_LoreHours\t{n} hodina|{n} hodiny|{n} "
                                    "hodin\n"};
    const auto parsed = Parse(bytes, PluralRule::kOneOther);
    CHECK(parsed.table.Rule() == PluralRule::kCzech);
    CHECK(parsed.table.Plural(Key::kLoreHours, 3) == "3 hodiny");
    CHECK(Parse(bytes, PluralRule::kEastSlavic).table.Rule() == PluralRule::kCzech);

    const auto bad = Parse("$DeathOfSkills_Plural\tslavic\n", PluralRule::kPolish);
    CHECK(bad.table.Rule() == PluralRule::kPolish);
    CHECK(bad.report.rejected == std::vector<std::string>{"$DeathOfSkills_Plural"});
}

TEST_CASE("a value may drop or move placeholders, but not add ones its English lacks")
{
    CHECK(Valid(Key::kDeathGoldTaken, "{amount} {item}: {taker}"));
    CHECK(Valid(Key::kDeathGoldTaken, "Gold gone."));
    CHECK_FALSE(Valid(Key::kDeathGoldTaken, "{who} took it"));
    CHECK(Valid(Key::kDeathSkills, "{n} x|{n} y|{n} z"));
    CHECK_FALSE(Valid(Key::kDeathSkills, "{skill}"));
    // braces around anything but a lowercase name are just text
    CHECK(Valid(Key::kDeathNoSkillLost, "{Not} {a b} {}"));
}

TEST_CASE("a menu format must make the same conversions as its English")
{
    CHECK(Valid(Key::kMenuFormatHighest, "Max %d"));
    CHECK(Valid(Key::kMenuFormatHighest, "%d max, 100%%"));
    CHECK_FALSE(Valid(Key::kMenuFormatHighest, "Max"));
    CHECK_FALSE(Valid(Key::kMenuFormatHighest, "%s"));
    CHECK_FALSE(Valid(Key::kMenuFormatHighest, "%d %d"));
    CHECK_FALSE(Valid(Key::kMenuFormatHighest, "100%"));
    CHECK_FALSE(Valid(Key::kMenuFormatSeconds, "%.1f s"));
}

TEST_CASE("text shown as a format keeps its percent signs")
{
    CHECK(PrintfSafe("50%") == "50%%");
    CHECK(PrintfSafe("Off") == "Off");
}

TEST_CASE("the shipped English file is UTF-16 and says exactly what the built-in table says")
{
    const auto bytes = ReadFile("release/Interface/Translations/DeathOfSkills_ENGLISH.txt");
    REQUIRE(bytes.size() > 2);
    CHECK(bytes.starts_with("\xFF\xFE"));

    const auto parsed = Parse(bytes, PluralRule::kOneOther);
    CHECK(parsed.report.loaded == kKeyCount);
    CHECK(parsed.report.unknown.empty());
    CHECK(parsed.report.rejected.empty());
    for (std::size_t i = 0; i < kKeyCount; ++i)
    {
        const auto key = static_cast<Key>(i);
        INFO(Name(key));
        CHECK(parsed.table.Get(key) == English(key));
    }

    // SKSE reads the same file into the game's own table, a line at a time into 512 characters
    const auto text = Decode(bytes);
    for (std::size_t start = 0; start < text.size();)
    {
        const auto end  = (std::min)(text.find('\n', start), text.size());
        const auto line = std::string_view{text}.substr(start, end - start);
        INFO(line);
        CHECK(line.size() < 512);
        start = end + 1;
    }
}

TEST_CASE("a separator may be translated as nothing, other keys may not")
{
    const auto parsed =
        Parse("$DeathOfSkills_DeathSentenceSeparator\t\n$DeathOfSkills_DeathNoSkillLost\t\n", PluralRule::kNone);
    CHECK(parsed.table.Get(Key::kDeathSentenceSeparator).empty());
    CHECK(parsed.table.Get(Key::kDeathNoSkillLost) == English(Key::kDeathNoSkillLost));
    CHECK(parsed.report.loaded == 1);
}
