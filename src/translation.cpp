#include "translation.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <format>
#include <span>

namespace
{
using namespace DeathOfSkills::Translation;

using Arg = std::pair<std::string_view, std::string_view>;

enum class Kind
{
    kText,
    kPlural,
    kFormat,
    kSpacing,
};

struct Entry
{
    std::string_view name;
    std::string_view english;
    Kind kind;
};

constexpr std::array<Entry, kKeyCount> kEntries{{
#define DEATH_OF_SKILLS_KEY(a_name, a_kind, a_english) {"$DeathOfSkills_" #a_name, a_english, Kind::k##a_kind},
    DEATH_OF_SKILLS_KEYS(DEATH_OF_SKILLS_KEY)
#undef DEATH_OF_SKILLS_KEY
}};

const Entry& EntryOf(Key a_key)
{
    return kEntries[static_cast<std::size_t>(a_key)];
}

std::string_view Trim(std::string_view a_text)
{
    const auto first = a_text.find_first_not_of(" \t");
    if (first == std::string_view::npos)
    {
        return {};
    }
    return a_text.substr(first, a_text.find_last_not_of(" \t") - first + 1);
}

std::string Lower(std::string_view a_text)
{
    std::string text{a_text};
    for (auto& c : text)
    {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return text;
}

std::string_view Form(std::string_view a_forms, std::size_t a_index)
{
    std::size_t start = 0;
    for (std::size_t i = 0; i < a_index; ++i)
    {
        const auto bar = a_forms.find('|', start);
        // too few forms: the last one stands in for the rest
        if (bar == std::string_view::npos)
        {
            break;
        }
        start = bar + 1;
    }
    return a_forms.substr(start, a_forms.find('|', start) - start);
}

// the conversions a printf format makes, or nothing when one is not of the plain kind the menu uses
std::optional<std::vector<std::string_view>> Conversions(std::string_view a_text)
{
    constexpr std::string_view kFlags{"-+ #0"};
    constexpr std::string_view kTypes{"diufFeEgGxXo"};
    const auto digit = [&](std::size_t a_at)
    { return a_at < a_text.size() && a_text[a_at] >= '0' && a_text[a_at] <= '9'; };

    std::vector<std::string_view> found;
    for (std::size_t i = 0; i < a_text.size(); ++i)
    {
        if (a_text[i] != '%')
        {
            continue;
        }
        if (i + 1 < a_text.size() && a_text[i + 1] == '%')
        {
            ++i;
            continue;
        }

        const auto start = i++;
        while (i < a_text.size() && kFlags.contains(a_text[i]))
        {
            ++i;
        }
        while (digit(i))
        {
            ++i;
        }
        if (i < a_text.size() && a_text[i] == '.')
        {
            ++i;
            while (digit(i))
            {
                ++i;
            }
        }
        if (i >= a_text.size() || !kTypes.contains(a_text[i]))
        {
            return std::nullopt;
        }
        found.push_back(a_text.substr(start, i - start + 1));
    }
    return found;
}

void AppendUtf8(std::string& a_text, char32_t a_code)
{
    if (a_code < 0x80)
    {
        a_text += static_cast<char>(a_code);
    }
    else if (a_code < 0x800)
    {
        a_text += static_cast<char>(0xC0 | (a_code >> 6));
        a_text += static_cast<char>(0x80 | (a_code & 0x3F));
    }
    else if (a_code < 0x10000)
    {
        a_text += static_cast<char>(0xE0 | (a_code >> 12));
        a_text += static_cast<char>(0x80 | ((a_code >> 6) & 0x3F));
        a_text += static_cast<char>(0x80 | (a_code & 0x3F));
    }
    else
    {
        a_text += static_cast<char>(0xF0 | (a_code >> 18));
        a_text += static_cast<char>(0x80 | ((a_code >> 12) & 0x3F));
        a_text += static_cast<char>(0x80 | ((a_code >> 6) & 0x3F));
        a_text += static_cast<char>(0x80 | (a_code & 0x3F));
    }
}

std::string FromUtf16(std::string_view a_bytes)
{
    constexpr char32_t kReplacement{0xFFFD};
    const auto unit = [&](std::size_t a_at)
    {
        const auto first  = static_cast<unsigned char>(a_bytes[a_at]);
        const auto second = static_cast<unsigned char>(a_bytes[a_at + 1]);
        return static_cast<char32_t>(first | (second << 8));
    };

    std::string text;
    text.reserve(a_bytes.size() / 2);
    for (std::size_t i = 0; i + 1 < a_bytes.size(); i += 2)
    {
        auto code = unit(i);
        if (code >= 0xD800 && code <= 0xDBFF)
        {
            const auto low = i + 3 < a_bytes.size() ? unit(i + 2) : char32_t{0};
            if (low >= 0xDC00 && low <= 0xDFFF)
            {
                code = static_cast<char32_t>(0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00));
                i += 2;
            }
            else
            {
                code = kReplacement;
            }
        }
        else if (code >= 0xDC00 && code <= 0xDFFF)
        {
            code = kReplacement;
        }
        AppendUtf8(text, code);
    }
    return text;
}
} // namespace

DeathOfSkills::Translation::PluralRule DeathOfSkills::Translation::RuleFor(std::string_view a_language)
{
    const auto language = Lower(Trim(a_language));
    if (language == "french")
    {
        return PluralRule::kFrench;
    }
    if (language == "russian" || language == "ukrainian" || language == "belarusian")
    {
        return PluralRule::kEastSlavic;
    }
    if (language == "polish")
    {
        return PluralRule::kPolish;
    }
    if (language == "czech" || language == "slovak")
    {
        return PluralRule::kCzech;
    }
    if (language == "japanese" || language == "chinese" || language == "korean")
    {
        return PluralRule::kNone;
    }
    return PluralRule::kOneOther;
}

std::optional<DeathOfSkills::Translation::PluralRule> DeathOfSkills::Translation::ParseRule(std::string_view a_name)
{
    constexpr std::pair<std::string_view, PluralRule> kRules[]{
        {"one-other", PluralRule::kOneOther}, {"french", PluralRule::kFrench}, {"east-slavic", PluralRule::kEastSlavic},
        {"polish", PluralRule::kPolish},      {"czech", PluralRule::kCzech},   {"none", PluralRule::kNone},
    };
    const auto name = Lower(Trim(a_name));
    for (const auto& [text, rule] : kRules)
    {
        if (name == text)
        {
            return rule;
        }
    }
    return std::nullopt;
}

std::size_t DeathOfSkills::Translation::FormIndex(PluralRule a_rule, double a_count)
{
    const auto count = std::isfinite(a_count) ? std::fabs(a_count) : 0.0;

    switch (a_rule)
    {
        case PluralRule::kOneOther:
            return count == 1.0 ? 0 : 1;
        case PluralRule::kFrench:
            return count < 2.0 ? 0 : 1;
        case PluralRule::kNone:
            return 0;
        default:
            break;
    }

    // the Slavic languages give a fraction the "few" form, as CLDR has it
    if (count != std::floor(count))
    {
        return 1;
    }
    const auto lastTwo = static_cast<int>(std::fmod(count, 100.0));
    const auto last    = lastTwo % 10;
    const auto few     = last >= 2 && last <= 4 && (lastTwo < 12 || lastTwo > 14);
    switch (a_rule)
    {
        case PluralRule::kEastSlavic:
            return last == 1 && lastTwo != 11 ? 0 : (few ? 1 : 2);
        case PluralRule::kPolish:
            return count == 1.0 ? 0 : (few ? 1 : 2);
        case PluralRule::kCzech:
        default:
            return count == 1.0 ? 0 : (count >= 2.0 && count <= 4.0 ? 1 : 2);
    }
}

std::string_view DeathOfSkills::Translation::Name(Key a_key)
{
    return EntryOf(a_key).name;
}

std::string_view DeathOfSkills::Translation::English(Key a_key)
{
    return EntryOf(a_key).english;
}

std::optional<DeathOfSkills::Translation::Key> DeathOfSkills::Translation::Find(std::string_view a_name)
{
    for (std::size_t i = 0; i < kKeyCount; ++i)
    {
        if (kEntries[i].name == a_name)
        {
            return static_cast<Key>(i);
        }
    }
    return std::nullopt;
}

std::string DeathOfSkills::Translation::Number(double a_number)
{
    // {:g} would write a million as 1e+06
    if (std::isfinite(a_number) && a_number == std::floor(a_number) && std::fabs(a_number) < 1e15)
    {
        return std::format("{}", static_cast<long long>(a_number));
    }
    return std::format("{:g}", a_number);
}

DeathOfSkills::Translation::Table::Table()
{
    for (std::size_t i = 0; i < kKeyCount; ++i)
    {
        m_text[i] = kEntries[i].english;
    }
}

std::string DeathOfSkills::Translation::Table::Fill(Key a_key, Args a_args) const
{
    return Substitute(Get(a_key), std::span<const Arg>{a_args.begin(), a_args.size()});
}

std::string DeathOfSkills::Translation::Table::Plural(Key a_key, double a_count, Args a_args) const
{
    const auto count = Number(a_count);
    std::vector<Arg> args(a_args.begin(), a_args.end());
    args.emplace_back("n", count);
    return Substitute(Form(Get(a_key), FormIndex(m_rule, a_count)), args);
}

const DeathOfSkills::Translation::Table& DeathOfSkills::Translation::Defaults()
{
    static const Table table;
    return table;
}

std::string DeathOfSkills::Translation::Decode(std::string_view a_bytes)
{
    if (a_bytes.starts_with("\xFF\xFE"))
    {
        return FromUtf16(a_bytes.substr(2));
    }
    if (a_bytes.starts_with("\xEF\xBB\xBF"))
    {
        return std::string{a_bytes.substr(3)};
    }
    return std::string{a_bytes};
}

std::string DeathOfSkills::Translation::Unescape(std::string_view a_text)
{
    std::string text;
    for (std::size_t i = 0; i < a_text.size(); ++i)
    {
        if (a_text[i] == '\\' && i + 1 < a_text.size() && a_text[i + 1] == 'n')
        {
            text += '\n';
            ++i;
        }
        else
        {
            text += a_text[i];
        }
    }
    return text;
}

bool DeathOfSkills::Translation::Valid(Key a_key, std::string_view a_text)
{
    const auto& entry = EntryOf(a_key);
    if (entry.kind == Kind::kFormat)
    {
        const auto conversions = Conversions(a_text);
        return conversions && conversions == Conversions(entry.english);
    }

    auto allowed = Placeholders(entry.english);
    if (entry.kind == Kind::kPlural)
    {
        allowed.emplace_back("n");
    }
    return std::ranges::all_of(Placeholders(a_text),
                               [&](std::string_view a_name) { return std::ranges::contains(allowed, a_name); });
}

DeathOfSkills::Translation::Parsed DeathOfSkills::Translation::Parse(std::string_view a_bytes, PluralRule a_rule)
{
    Parsed parsed;
    std::optional<PluralRule> fileRule;
    std::array<bool, kKeyCount> loaded{};

    const auto text = Decode(a_bytes);
    std::string_view rest{text};
    while (!rest.empty())
    {
        const auto end = rest.find('\n');
        auto line      = rest.substr(0, end);
        rest           = end == std::string_view::npos ? std::string_view{} : rest.substr(end + 1);
        if (line.ends_with('\r'))
        {
            line.remove_suffix(1);
        }

        const auto tab = line.find('\t');
        if (!line.starts_with('$') || tab == std::string_view::npos)
        {
            continue;
        }
        const auto name  = line.substr(0, tab);
        const auto value = line.substr(tab + 1);

        if (name == kPluralKey)
        {
            if (const auto rule = ParseRule(value))
            {
                fileRule = rule;
            }
            else
            {
                parsed.report.rejected.emplace_back(name);
            }
            continue;
        }

        const auto key = Find(name);
        if (!key)
        {
            parsed.report.unknown.emplace_back(name);
            continue;
        }
        // an empty value is a key not translated yet, but a separator may well be nothing
        if (value.empty() && EntryOf(*key).kind != Kind::kSpacing)
        {
            continue;
        }

        auto translated = Unescape(value);
        if (!Valid(*key, translated))
        {
            parsed.report.rejected.emplace_back(name);
            continue;
        }
        parsed.table.Set(*key, std::move(translated));
        loaded[static_cast<std::size_t>(*key)] = true;
    }

    parsed.report.loaded = static_cast<std::size_t>(std::ranges::count(loaded, true));
    parsed.table.SetRule(fileRule.value_or(a_rule));
    return parsed;
}

std::string DeathOfSkills::Translation::PrintfSafe(std::string_view a_text)
{
    std::string text;
    for (const auto c : a_text)
    {
        text += c;
        if (c == '%')
        {
            text += '%';
        }
    }
    return text;
}

std::string_view DeathOfSkills::Translation::PickForm(std::string_view a_forms, PluralRule a_rule, double a_count)
{
    return Form(a_forms, FormIndex(a_rule, a_count));
}

std::string DeathOfSkills::Translation::Substitute(
    std::string_view a_text, std::span<const std::pair<std::string_view, std::string_view>> a_args)
{
    std::string text;
    text.reserve(a_text.size());
    std::size_t at = 0;
    while (at < a_text.size())
    {
        const auto open = a_text.find('{', at);
        if (open == std::string_view::npos)
        {
            text += a_text.substr(at);
            break;
        }
        text += a_text.substr(at, open - at);

        const auto close = a_text.find('}', open + 1);
        if (close == std::string_view::npos)
        {
            text += a_text.substr(open);
            break;
        }
        const auto name = a_text.substr(open + 1, close - open - 1);
        const auto arg  = std::ranges::find(a_args, name, &std::pair<std::string_view, std::string_view>::first);
        if (arg == a_args.end())
        {
            // not ours, so it stays; what follows the brace may still hold one
            text += '{';
            at = open + 1;
            continue;
        }
        text += arg->second;
        at = close + 1;
    }
    return text;
}

std::vector<std::string_view> DeathOfSkills::Translation::Placeholders(std::string_view a_text)
{
    std::vector<std::string_view> names;
    for (auto open = a_text.find('{'); open != std::string_view::npos; open = a_text.find('{', open + 1))
    {
        const auto close = a_text.find('}', open + 1);
        if (close == std::string_view::npos)
        {
            break;
        }
        const auto name = a_text.substr(open + 1, close - open - 1);
        if (!name.empty() && std::ranges::all_of(name, [](char a_c) { return a_c >= 'a' && a_c <= 'z'; }))
        {
            names.push_back(name);
        }
    }
    return names;
}
