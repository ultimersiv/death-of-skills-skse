#include "death-story.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>

#include "skill-loss.h"

namespace
{
using namespace DeathOfSkills::DeathStory;
using DeathOfSkills::Translation::Key;
namespace Lore = DeathOfSkills::Lore;

constexpr std::array<std::string_view, kPatronCount> kPatronNames{"Akatosh", "Arkay", "Tsun", "Hermaeus Mora",
                                                                  "Sanguine"};

// the sections the images are kept under, in actor value order
constexpr std::array<std::string_view, DeathOfSkills::SkillLoss::kSkillCount> kSkillNames{
    "One-Handed",  "Two-Handed",  "Archery",     "Block",    "Smithing",    "Heavy Armor",
    "Light Armor", "Pickpocket",  "Lockpicking", "Sneak",    "Alchemy",     "Speech",
    "Alteration",  "Conjuration", "Destruction", "Illusion", "Restoration", "Enchanting",
};

using Names = std::vector<std::string_view>;

struct Known
{
    std::string_view section;
    Names placeholders;
    std::size_t maxCharacters;
};

// the sections every patron shares
const std::vector<Known>& Shared()
{
    static const std::vector<Known> known{
        {"Patron Question", {}, kLineCharacters},
        {"Skills Lost", {"list", "amount"}, kLineCharacters},
        {"Levels Lost", {"list", "levels"}, kLineCharacters},
        {"Nothing Lost", {}, kLineCharacters},
        {"Gold Taken", {"taker", "amount", "item"}, kLineCharacters},
        {"Gold And Souls", {"taker", "amount", "item", "n"}, kLineCharacters},
        {"Gold Kept", {}, kLineCharacters},
        {"Souls", {"dragon", "n"}, kLineCharacters},
        {"Stress", {}, kLineCharacters},
        {"First Skills", {"who", "amount", "levelrule"}, kLineCharacters},
        {"First Gold", {"percent"}, kLineCharacters},
        {"First Calm", {}, kLineCharacters},
        {"Spared Skills", {"list"}, kLineCharacters},
        {"Spared Gold", {"taker"}, kLineCharacters},
        {"Spared Souls", {"dragon"}, kLineCharacters},
    };
    return known;
}

// the sections each patron has, after its name
const std::vector<Known>& PerPatron()
{
    static const std::vector<Known> known{
        {"1", {"deaths"}, kLineCharacters},
        {"2", {"deaths"}, kLineCharacters},
        {"3", {"deaths"}, kLineCharacters},
        {"4", {"deaths"}, kLineCharacters},
        {"5", {"deaths"}, kLineCharacters},
        {"Fall", {}, kLineCharacters},
        {"Skills", {}, kLineCharacters},
        {"Closing", {"rest", "next"}, kLineCharacters},
        {"Closing Max", {"rest"}, kLineCharacters},
        {"Closing Endless", {}, kLineCharacters},
        {"Closing Off", {}, kLineCharacters},
        {"First", {}, kFirstCharacters},
        {"First Fall", {}, kLineCharacters},
        {"First Streak", {"rest"}, kLineCharacters},
        {"First Streak Endless", {}, kLineCharacters},
        {"Quiz Ask", {}, kLineCharacters},
        {"Quiz Right", {}, kLineCharacters},
        {"Quiz Wrong", {}, kLineCharacters},
        {"Quiz Accepted", {}, kLineCharacters},
        {"Quiz Reveal", {"answer"}, kLineCharacters},
        {"First Quiz", {}, kLineCharacters},
    };
    return known;
}

std::string Capitalize(std::string a_text)
{
    if (!a_text.empty() && a_text.front() >= 'a' && a_text.front() <= 'z')
    {
        a_text.front() = static_cast<char>(a_text.front() - 'a' + 'A');
    }
    return a_text;
}

// the a_index-th of a list split by |, empty when there are fewer
std::string_view Nth(std::string_view a_list, std::size_t a_index)
{
    std::size_t start = 0;
    for (std::size_t i = 0; i < a_index; ++i)
    {
        const auto bar = a_list.find('|', start);
        if (bar == std::string_view::npos)
        {
            return {};
        }
        start = bar + 1;
    }
    return a_list.substr(start, a_list.find('|', start) - start);
}

std::string Section(std::string_view a_patron, std::string_view a_suffix)
{
    return std::format("{} {}", a_patron, a_suffix);
}

std::string_view VerdictSection(DeathOfSkills::Quiz::Outcome a_outcome)
{
    switch (a_outcome)
    {
        case DeathOfSkills::Quiz::Outcome::kRight:
            return "Quiz Right";
        case DeathOfSkills::Quiz::Outcome::kWrong:
            return "Quiz Wrong";
        default:
            return "Quiz Accepted";
    }
}

void Add(std::vector<std::string>& a_pieces, std::optional<std::string> a_piece)
{
    if (a_piece && !a_piece->empty())
    {
        a_pieces.push_back(std::move(*a_piece));
    }
}

// a box shows only so much, so the story goes on in the next one, between sentences
std::vector<std::string> Pack(const std::vector<std::string>& a_pieces, std::string_view a_separator)
{
    std::vector<std::string> boxes;
    for (const auto& piece : a_pieces)
    {
        if (piece.empty())
        {
            continue;
        }
        if (!boxes.empty() &&
            Lore::Characters(boxes.back()) + Lore::Characters(a_separator) + Lore::Characters(piece) <= kBoxCharacters)
        {
            boxes.back() += a_separator;
            boxes.back() += piece;
            continue;
        }
        boxes.push_back(piece);
    }
    return boxes;
}
} // namespace

std::string_view DeathOfSkills::DeathStory::SectionName(Patron a_patron)
{
    const auto index = static_cast<std::int32_t>(a_patron);
    return index >= 0 && index < kPatronCount ? kPatronNames[static_cast<std::size_t>(index)]
                                              : kPatronNames[static_cast<std::size_t>(kFallbackPatron)];
}

std::optional<Patron> DeathOfSkills::DeathStory::FromIndex(std::int32_t a_index)
{
    if (a_index < 0 || a_index >= kPatronCount)
    {
        return std::nullopt;
    }
    return static_cast<Patron>(a_index);
}

std::optional<DeathOfSkills::Lore::Rule> DeathOfSkills::DeathStory::RuleFor(std::string_view a_section)
{
    for (const auto& known : Shared())
    {
        if (known.section == a_section)
        {
            return Lore::Rule{known.placeholders, known.maxCharacters};
        }
    }

    if (a_section.starts_with("Skill "))
    {
        if (std::ranges::contains(kSkillNames, a_section.substr(6)))
        {
            return Lore::Rule{{}, kImageCharacters};
        }
        return std::nullopt;
    }

    for (const auto patron : kPatronNames)
    {
        if (!a_section.starts_with(patron) || a_section.size() <= patron.size() + 1 || a_section[patron.size()] != ' ')
        {
            continue;
        }
        const auto suffix = a_section.substr(patron.size() + 1);
        for (const auto& known : PerPatron())
        {
            if (known.section == suffix)
            {
                return Lore::Rule{known.placeholders, known.maxCharacters};
            }
        }
    }
    return std::nullopt;
}

DeathOfSkills::DeathStory::Teller::Teller(const Lore::File& a_lore, const Translation::Table& a_text, Random a_random)
    : m_lore(a_lore),
      m_text(a_text),
      m_random(std::move(a_random))
{
}

std::optional<std::string> DeathOfSkills::DeathStory::Teller::Pick(std::string_view a_section, const Fills& a_fills,
                                                                   double a_count, bool a_sentence)
{
    const auto* lines = m_lore.Find(a_section);
    if (!lines)
    {
        return std::nullopt;
    }

    // a line asking for something this death cannot give is passed over
    std::vector<std::size_t> candidates;
    for (std::size_t i = 0; i < lines->size(); ++i)
    {
        const auto wanted = Translation::Placeholders((*lines)[i]);
        if (std::ranges::all_of(wanted, [&](std::string_view a_name)
                                { return std::ranges::contains(a_fills, a_name, &Fills::value_type::first); }))
        {
            candidates.push_back(i);
        }
    }
    if (candidates.empty())
    {
        return std::nullopt;
    }

    const auto last = m_last.find(a_section);
    if (candidates.size() > 1 && last != m_last.end())
    {
        std::erase(candidates, last->second);
    }
    const auto chosen = candidates[m_random(candidates.size()) % candidates.size()];
    m_last.insert_or_assign(std::string{a_section}, chosen);

    const auto form = Translation::PickForm((*lines)[chosen], m_text.Rule(), a_count);
    auto text       = Translation::Substitute(form, a_fills);
    // a line starting with a placeholder ("{list} loses ...") still starts its sentence with a capital
    return a_sentence ? Capitalize(std::move(text)) : text;
}

std::string DeathOfSkills::DeathStory::Teller::Words(std::int64_t a_number) const
{
    constexpr std::int64_t kMaxWord{20};
    if (a_number >= 0 && a_number <= kMaxWord)
    {
        const auto word = Nth(m_text.Get(Key::kLoreNumbers), static_cast<std::size_t>(a_number));
        if (!word.empty())
        {
            return std::string{word};
        }
    }
    return std::to_string(a_number);
}

std::string DeathOfSkills::DeathStory::Teller::Join(const std::vector<std::string>& a_items) const
{
    std::string text;
    for (std::size_t i = 0; i < a_items.size(); ++i)
    {
        if (i > 0)
        {
            text += m_text.Get(i + 1 == a_items.size() ? Key::kLoreListLast : Key::kLoreListSeparator);
        }
        text += a_items[i];
    }
    return text;
}

std::string DeathOfSkills::DeathStory::Teller::Counted(Key a_key, double a_count, std::string_view a_number) const
{
    const std::pair<std::string_view, std::string_view> fills[]{{"n", a_number}};
    return Translation::Substitute(Translation::PickForm(m_text.Get(a_key), m_text.Rule(), a_count), fills);
}

std::string DeathOfSkills::DeathStory::Teller::Count(std::size_t a_skills) const
{
    return Counted(Key::kLoreSkillCount, static_cast<double>(a_skills), Words(static_cast<std::int64_t>(a_skills)));
}

std::string DeathOfSkills::DeathStory::Teller::Amount(std::int32_t a_percent) const
{
    switch (a_percent)
    {
        case 25:
            return std::string{m_text.Get(Key::kLoreAmountQuarter)};
        case 50:
            return std::string{m_text.Get(Key::kLoreAmountHalf)};
        case 75:
            return std::string{m_text.Get(Key::kLoreAmountThreeQuarters)};
        case 100:
            return std::string{m_text.Get(Key::kLoreAmountFull)};
        default:
            return m_text.Fill(Key::kLoreAmountPercent, {{"n", std::to_string(a_percent)}});
    }
}

std::string DeathOfSkills::DeathStory::Teller::Who(const Rules& a_rules) const
{
    if (static_cast<std::size_t>(a_rules.skillCount) >= a_rules.skillsTicked)
    {
        return std::string{
            m_text.Get(a_rules.skillsTicked >= SkillLoss::kSkillCount ? Key::kLoreWhoEvery : Key::kLoreWhoTicked)};
    }
    return Counted(Key::kLoreWhoHighest, static_cast<double>(a_rules.skillCount), Words(a_rules.skillCount));
}

std::optional<std::string> DeathOfSkills::DeathStory::Teller::Rest(const Streak& a_streak) const
{
    std::string hours;
    if (a_streak.sleepHours)
    {
        const auto value = *a_streak.sleepHours;
        const auto whole = value == std::floor(value);
        const auto count = whole ? Words(static_cast<std::int64_t>(value)) : Translation::Number(value);
        hours            = Counted(Key::kLoreHours, value, count);
        if (a_streak.sleepsNeeded > 1)
        {
            const auto times = Words(a_streak.sleepsNeeded);
            const std::pair<std::string_view, std::string_view> fills[]{{"hours", hours}, {"n", times}};
            hours = Translation::Substitute(
                Translation::PickForm(m_text.Get(Key::kLoreSleepTimes), m_text.Rule(), a_streak.sleepsNeeded), fills);
        }
    }

    if (!hours.empty() && a_streak.cure)
    {
        return m_text.Fill(Key::kLoreRestBoth, {{"hours", hours}});
    }
    if (!hours.empty())
    {
        return m_text.Fill(Key::kLoreRestSleep, {{"hours", hours}});
    }
    if (a_streak.cure)
    {
        return std::string{m_text.Get(Key::kLoreRestCure)};
    }
    return std::nullopt;
}

std::optional<std::string> DeathOfSkills::DeathStory::Teller::Images(const Death& a_death)
{
    if (a_death.skills.empty())
    {
        return std::nullopt;
    }

    std::vector<std::string> images;
    for (const auto& skill : a_death.skills)
    {
        if (images.size() >= kMaxImages)
        {
            break;
        }
        if (skill.index < kSkillNames.size())
        {
            // an image goes mid-sentence, after the lead-in's colon, so it keeps the case it was written in
            if (auto image = Pick(Section("Skill", kSkillNames[skill.index]), {}, 1.0, false))
            {
                images.push_back(std::move(*image));
            }
        }
    }
    if (images.empty())
    {
        return std::nullopt;
    }

    const auto lead = Pick(Section(SectionName(a_death.patron), "Skills"));
    if (!lead)
    {
        return std::nullopt;
    }
    return *lead + " " + Join(images) + ".";
}

DeathOfSkills::DeathStory::Teller::SkillParts DeathOfSkills::DeathStory::Teller::Skills(const Death& a_death,
                                                                                        bool a_named)
{
    SkillParts parts;
    if (a_death.skills.empty())
    {
        if (a_death.lossOn)
        {
            parts.nothing = Pick("Nothing Lost");
        }
        return parts;
    }

    std::vector<std::string> progress;
    std::vector<std::string> levelled;
    std::vector<std::string> levels;
    // one amount for all of them; a skill that had less to lose lost "up to" it
    bool shortBar{false};
    for (const auto& skill : a_death.skills)
    {
        if (skill.levelLost)
        {
            levelled.push_back(skill.name);
            levels.push_back(std::to_string(skill.level));
            continue;
        }
        progress.push_back(skill.name);
        shortBar = shortBar || std::lround(skill.percent) < a_death.lossPercent;
    }

    const auto list = [&](const std::vector<std::string>& a_names)
    {
        if (!a_named)
        {
            return Count(a_names.size());
        }
        if (a_names.size() <= kMaxNamed)
        {
            return Join(a_names);
        }
        return m_text.Fill(Key::kLoreSkillsAmong,
                           {{"count", Count(a_names.size())},
                            {"names", Join(std::vector<std::string>(a_names.begin(), a_names.begin() + 2))}});
    };

    if (!progress.empty())
    {
        const auto amount = Amount(a_death.lossPercent);
        const auto told   = shortBar ? m_text.Fill(Key::kLoreAmountUpTo, {{"amount", amount}}) : amount;
        const auto names  = list(progress);
        parts.lost = Pick("Skills Lost", {{"list", names}, {"amount", told}}, static_cast<double>(progress.size()));
    }
    if (!levelled.empty())
    {
        const auto names = list(levelled);
        const auto count = static_cast<double>(levelled.size());
        if (a_named && levelled.size() <= kMaxLevelsNamed)
        {
            const auto numbers = Join(levels);
            parts.levels       = Pick("Levels Lost", {{"list", names}, {"levels", numbers}}, count);
        }
        else
        {
            parts.levels = Pick("Levels Lost", {{"list", names}}, count);
        }
    }
    return parts;
}

std::vector<std::string> DeathOfSkills::DeathStory::Teller::Spoils(const Death& a_death)
{
    std::vector<std::string> pieces;
    const auto* gold    = a_death.gold && a_death.gold->amount > 0 ? &*a_death.gold : nullptr;
    const auto* souls   = a_death.souls && a_death.souls->count > 0 ? &*a_death.souls : nullptr;
    const auto together = gold && souls && souls->tookGold;

    if (gold)
    {
        const auto amount = std::to_string(gold->amount);
        if (together)
        {
            const auto count = Words(souls->count);
            Add(pieces,
                Pick("Gold And Souls", {{"taker", gold->taker}, {"amount", amount}, {"item", gold->item}, {"n", count}},
                     static_cast<double>(souls->count)));
        }
        else
        {
            Add(pieces, Pick("Gold Taken", {{"taker", gold->taker}, {"amount", amount}, {"item", gold->item}}));
        }
    }
    else if (a_death.goldKept)
    {
        Add(pieces, Pick("Gold Kept"));
    }

    if (souls && !together)
    {
        const auto count = Words(souls->count);
        Add(pieces, Pick("Souls", {{"dragon", souls->dragon}, {"n", count}}, static_cast<double>(souls->count)));
    }
    return pieces;
}

std::optional<std::string> DeathOfSkills::DeathStory::Teller::Closing(const Death& a_death)
{
    const auto patron  = SectionName(a_death.patron);
    const auto& streak = a_death.streak;
    if (!streak.on)
    {
        return Pick(Section(patron, "Closing Off"));
    }

    // at the cap the price stops rising, so with nothing to end the streak every death costs the same from now on
    const auto rest = Rest(streak);
    if (streak.atMax)
    {
        return rest ? Pick(Section(patron, "Closing Max"), {{"rest", *rest}}) : Pick(Section(patron, "Closing Off"));
    }
    if (!rest)
    {
        return Pick(Section(patron, "Closing Endless"));
    }
    if (streak.nextSkills > 0)
    {
        const auto next = Count(static_cast<std::size_t>(streak.nextSkills));
        return Pick(Section(patron, "Closing"), {{"rest", *rest}, {"next", next}});
    }
    return Pick(Section(patron, "Closing"), {{"rest", *rest}});
}

std::vector<std::string> DeathOfSkills::DeathStory::Teller::Verdict(const Death& a_death)
{
    std::vector<std::string> pieces;
    if (!a_death.quiz)
    {
        return pieces;
    }

    const auto patron = SectionName(a_death.patron);
    const auto& quiz  = *a_death.quiz;
    Add(pieces, Pick(Section(patron, VerdictSection(quiz.outcome))));
    if (quiz.answer)
    {
        Add(pieces, Pick(Section(patron, "Quiz Reveal"), {{"answer", *quiz.answer}}));
    }
    return pieces;
}

std::vector<std::string> DeathOfSkills::DeathStory::Teller::Spared(const QuizResult& a_result)
{
    std::vector<std::string> pieces;
    if (!a_result.sparedSkills.empty())
    {
        const auto list = a_result.sparedSkills.size() <= kMaxNamed ? Join(a_result.sparedSkills)
                                                                    : Count(a_result.sparedSkills.size());
        Add(pieces, Pick("Spared Skills", {{"list", list}}, static_cast<double>(a_result.sparedSkills.size())));
    }
    if (a_result.sparedTaker)
    {
        Add(pieces, Pick("Spared Gold", {{"taker", *a_result.sparedTaker}}));
    }
    if (a_result.sparedDragon)
    {
        Add(pieces, Pick("Spared Souls", {{"dragon", *a_result.sparedDragon}}));
    }
    return pieces;
}

std::string DeathOfSkills::DeathStory::Teller::Ask(Patron a_patron, std::string_view a_question)
{
    const auto challenge = Pick(Section(SectionName(a_patron), "Quiz Ask"));
    return challenge ? *challenge + std::string{m_text.Get(Key::kLoreSentenceSeparator)} + std::string{a_question}
                     : std::string{a_question};
}

std::string DeathOfSkills::DeathStory::Teller::Regular(const Death& a_death)
{
    const auto patron = SectionName(a_death.patron);
    const auto tier   = std::clamp<std::uint32_t>(a_death.deaths, 1, kTiers);
    const auto deaths = Words(a_death.deaths);
    auto opening      = Pick(Section(patron, std::to_string(tier)), {{"deaths", deaths}});
    if (!opening)
    {
        return {};
    }

    // a right answer took nothing, so the story tells what it spared instead
    const auto right   = a_death.quiz && a_death.quiz->outcome == Quiz::Outcome::kRight;
    const auto fall    = a_death.fall ? Pick(Section(patron, "Fall")) : std::nullopt;
    const auto verdict = Verdict(a_death);
    const auto images  = right ? std::nullopt : Images(a_death);
    const auto named   = right ? SkillParts{} : Skills(a_death, true);
    const auto spoils  = right ? Spared(*a_death.quiz) : Spoils(a_death);
    const auto stress  = a_death.stress ? Pick("Stress") : std::nullopt;
    const auto closing = Closing(a_death);
    std::optional<SkillParts> counted;

    // too long for the box: the images go first, then the stress, the names of the skills, the fall (the player saw
    // it), the closing (the first death told the rules) and last of all the opening; what was taken always stays
    enum Trim
    {
        kNothing,
        kImages,
        kStress,
        kNames,
        kFall,
        kClosing,
        kOpening,
        kTooLong,
    };
    for (int trim = kNothing; trim < kTooLong; ++trim)
    {
        if (trim == kNames && !right)
        {
            counted = Skills(a_death, false);
        }
        const auto& skills = counted ? *counted : named;

        std::vector<std::string> pieces;
        if (trim < kOpening)
        {
            Add(pieces, opening);
        }
        if (trim < kFall)
        {
            Add(pieces, fall);
        }
        pieces.insert(pieces.end(), verdict.begin(), verdict.end());
        if (trim < kImages)
        {
            Add(pieces, images);
        }
        Add(pieces, skills.lost);
        Add(pieces, skills.levels);
        Add(pieces, skills.nothing);
        pieces.insert(pieces.end(), spoils.begin(), spoils.end());
        if (trim < kStress)
        {
            Add(pieces, stress);
        }
        if (trim < kClosing)
        {
            Add(pieces, closing);
        }

        std::string text;
        for (const auto& piece : pieces)
        {
            if (!text.empty())
            {
                text += m_text.Get(Key::kLoreSentenceSeparator);
            }
            text += piece;
        }
        if (Lore::Characters(text) <= kBoxCharacters)
        {
            return text;
        }
    }
    return {};
}

std::vector<std::string> DeathOfSkills::DeathStory::Teller::First(const Death& a_death, const Rules& a_rules)
{
    const auto patron = SectionName(a_death.patron);
    auto opening      = Pick(Section(patron, "First"));
    if (!opening)
    {
        return {};
    }

    std::vector<std::string> pieces;
    Add(pieces, std::move(opening));
    // the parts that make room when the story runs past kFirstBoxes; the costs and the rules never do
    std::optional<std::size_t> fall;
    std::optional<std::size_t> stress;
    if (a_death.fall)
    {
        fall = pieces.size();
        pieces.push_back(Pick(Section(patron, "Fall")).value_or(std::string{}));
    }

    // each cost this death had, then the rule it follows every time; no images, the rules need the room
    const auto skills = Skills(a_death, true);
    Add(pieces, skills.lost);
    Add(pieces, skills.levels);
    if (a_rules.skillCount > 0)
    {
        const auto who       = Who(a_rules);
        const auto amount    = Amount(a_death.lossPercent);
        const auto levelRule = a_rules.loseLevels ? std::string{m_text.Get(Key::kLoreLevelRule)} : std::string{};
        const auto paying    = (std::min)(static_cast<std::size_t>(a_rules.skillCount), a_rules.skillsTicked);
        Add(pieces, Pick("First Skills", {{"who", who}, {"amount", amount}, {"levelrule", levelRule}},
                         static_cast<double>(paying)));
    }

    for (auto& piece : Spoils(a_death))
    {
        pieces.push_back(std::move(piece));
    }
    if (a_rules.goldPercent)
    {
        const auto percent = Translation::Number(*a_rules.goldPercent);
        Add(pieces, Pick("First Gold", {{"percent", percent}}));
    }
    if (a_death.stress)
    {
        stress = pieces.size();
        pieces.push_back(Pick("Stress").value_or(std::string{}));
    }
    if (a_rules.calm)
    {
        Add(pieces, Pick("First Calm"));
    }
    if (a_rules.fallBack)
    {
        Add(pieces, Pick(Section(patron, "First Fall")));
    }

    // a streak only widens the skill loss and raises the gold, so with neither there is nothing to tell
    const auto widens = a_rules.skillCount > 0 && static_cast<std::size_t>(a_rules.skillCount) < a_rules.skillsTicked;
    if (a_death.streak.on && (widens || a_rules.goldPercent))
    {
        if (const auto rest = Rest(a_death.streak))
        {
            Add(pieces, Pick(Section(patron, "First Streak"), {{"rest", *rest}}));
        }
        else
        {
            Add(pieces, Pick(Section(patron, "First Streak Endless")));
        }
    }
    if (a_rules.quiz)
    {
        Add(pieces, Pick(Section(patron, "First Quiz")));
    }

    const auto separator = m_text.Get(Key::kLoreSentenceSeparator);
    auto boxes           = Pack(pieces, separator);
    for (const auto spare : {stress, fall})
    {
        if (spare && boxes.size() > kFirstBoxes)
        {
            pieces[*spare].clear();
            boxes = Pack(pieces, separator);
        }
    }
    return boxes;
}

std::string DeathOfSkills::DeathStory::Teller::Question()
{
    return Pick("Patron Question").value_or(std::string{});
}
