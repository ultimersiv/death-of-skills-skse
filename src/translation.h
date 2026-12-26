#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "translation-keys.h"

namespace DeathOfSkills::Translation
{
enum class Key : std::size_t
{
#define DEATH_OF_SKILLS_KEY(a_name, a_kind, a_english) k##a_name,
    DEATH_OF_SKILLS_KEYS(DEATH_OF_SKILLS_KEY)
#undef DEATH_OF_SKILLS_KEY
    kCount
};

inline constexpr std::size_t kKeyCount{static_cast<std::size_t>(Key::kCount)};

// sets the plural rule for the file it is in, whatever the game's language
inline constexpr std::string_view kPluralKey{"$DeathOfSkills_Plural"};

// which plural form a count takes, as the languages' own rules (CLDR) have it
enum class PluralRule
{
    kOneOther,   // 1 | everything else
    kFrench,     // 0 and 1 | everything else
    kEastSlavic, // 1, 21, 31 | 2-4, 22-24 | everything else
    kPolish,     // 1 | 2-4, 22-24 | everything else
    kCzech,      // 1 | 2-4 | everything else
    kNone,       // one form
};

// a_language as the game's sLanguage has it; a language not listed has one and other
PluralRule RuleFor(std::string_view a_language);
// the names a translation file gives with kPluralKey, e.g. "east-slavic"
std::optional<PluralRule> ParseRule(std::string_view a_name);
std::size_t FormIndex(PluralRule a_rule, double a_count);

std::string_view Name(Key a_key);
std::string_view English(Key a_key);
std::optional<Key> Find(std::string_view a_name);

// 6 as "6", 1.5 as "1.5", a million without an exponent
std::string Number(double a_number);

using Args = std::initializer_list<std::pair<std::string_view, std::string_view>>;

class Table
{
  public:
    // all English
    Table();

    std::string_view Get(Key a_key) const { return m_text[static_cast<std::size_t>(a_key)]; }
    // for ImGui, which takes C strings
    const char* CStr(Key a_key) const { return m_text[static_cast<std::size_t>(a_key)].c_str(); }
    // replaces each {name} given in a_args; any other {...} is left as written
    std::string Fill(Key a_key, Args a_args = {}) const;
    // picks the form a_count takes, then fills it, with {n} the count
    std::string Plural(Key a_key, double a_count, Args a_args = {}) const;

    PluralRule Rule() const { return m_rule; }
    void SetRule(PluralRule a_rule) { m_rule = a_rule; }
    void Set(Key a_key, std::string a_text) { m_text[static_cast<std::size_t>(a_key)] = std::move(a_text); }

  private:
    std::array<std::string, kKeyCount> m_text;
    PluralRule m_rule{PluralRule::kOneOther};
};

const Table& Defaults();

struct Report
{
    std::size_t loaded{0};
    std::vector<std::string> unknown;  // keys this version does not have
    std::vector<std::string> rejected; // values that would break the text; English is kept for them
};

struct Parsed
{
    Table table;
    Report report;
};

// a translation file's bytes: UTF-16 LE with a BOM as the game writes them, or UTF-8; one $Key<tab>Text per line
Parsed Parse(std::string_view a_bytes, PluralRule a_rule);

// the bytes as UTF-8, whatever of the two they came as
std::string Decode(std::string_view a_bytes);

// \n in a one-line value starts a new line
std::string Unescape(std::string_view a_text);

// any text, not only a key's: replaces each {name} given in a_args, leaving any other {...} as written
std::string Substitute(std::string_view a_text, std::span<const std::pair<std::string_view, std::string_view>> a_args);
// the form a_count takes among a_forms, split by |; too few forms and the last stands in for the rest
std::string_view PickForm(std::string_view a_forms, PluralRule a_rule, double a_count);
// the lowercase {name} placeholders a_text holds
std::vector<std::string_view> Placeholders(std::string_view a_text);

// false for a placeholder or printf conversion the English lacks, which would show wrong or crash
bool Valid(Key a_key, std::string_view a_text);

// for text ImGui must take as a format, so a % in it is shown, not read
std::string PrintfSafe(std::string_view a_text);
} // namespace DeathOfSkills::Translation
