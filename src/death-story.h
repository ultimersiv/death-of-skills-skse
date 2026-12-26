#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "lore.h"
#include "quiz.h"
#include "translation.h"

namespace DeathOfSkills::DeathStory
{
// who brought the player back; the numbers are the ini's
enum class Patron : std::int32_t
{
    kNone         = -1,
    kAkatosh      = 0,
    kArkay        = 1,
    kTsun         = 2,
    kHermaeusMora = 3,
    kSanguine     = 4,
};
inline constexpr std::int32_t kPatronCount{5};
// tells the stories of a character who has not chosen, and of every character with the question turned off
inline constexpr Patron kFallbackPatron{Patron::kAkatosh};

// a box sizes itself from a guess at its text and silently cuts the rest: a 660-character story showed only 13 lines
// in game (2026-12-11)
inline constexpr std::size_t kBoxCharacters{550};
// the first story's boxes after the patron's question; the user asked for no more (2026-12-11)
inline constexpr std::size_t kFirstBoxes{2};
// the streak tiers the openings are written for; deaths past the last use it
inline constexpr std::uint32_t kTiers{5};
// past this many skills a list is counted, with two named
inline constexpr std::size_t kMaxNamed{9};
// past this many skills the new levels are not named
inline constexpr std::size_t kMaxLevelsNamed{3};
inline constexpr std::size_t kMaxImages{3};
inline constexpr std::size_t kLineCharacters{300};
inline constexpr std::size_t kFirstCharacters{450};
inline constexpr std::size_t kImageCharacters{80};

// the name lore sections use for a patron, whatever the language: "Hermaeus Mora"
std::string_view SectionName(Patron a_patron);
std::optional<Patron> FromIndex(std::int32_t a_index);

// what the lines of a section may hold; nullopt for a section this version does not know
std::optional<Lore::Rule> RuleFor(std::string_view a_section);

struct Skill
{
    std::string name;
    std::size_t index{0};  // in actor value order from One-Handed, as SkillLoss counts them
    float percent{0.0f};   // of a full bar, lost; not read when a level went
    bool levelLost{false}; // the bar was empty, so a level went
    std::int32_t level{0}; // after the death
};

struct Gold
{
    std::int32_t amount{0};
    std::string taker;
    std::string item; // as the message names it, already made plural
};

struct Souls
{
    std::int32_t count{0};
    std::string dragon;
    bool tookGold{false}; // the dragon also took the gold, so one sentence names it for both
};

// how the streak ends, and what the next death would cost
struct Streak
{
    bool on{true};
    bool atMax{false};            // the next death costs no more than this one
    std::optional<float> sleepHours;
    std::int32_t sleepsNeeded{1}; // how many sleeps that long
    bool cure{true};
    std::int32_t nextSkills{0};   // skills the next death hits, 0 with no skill loss
};

// how the quiz went, when the death asked one
struct QuizResult
{
    Quiz::Outcome outcome{Quiz::Outcome::kAccepted};
    std::optional<std::string> answer; // the right one, when it is told
    // a right answer: what the death would have taken
    std::vector<std::string> sparedSkills;
    std::optional<std::string> sparedTaker;
    std::optional<std::string> sparedDragon;
};

struct Death
{
    Patron patron{kFallbackPatron};
    std::uint32_t deaths{1}; // this one included, since the streak last ended
    bool fall{false};        // a deadly fall put the player back on solid ground
    bool lossOn{true};       // skills can pay at all
    std::int32_t lossPercent{50};
    std::vector<Skill> skills;
    std::optional<Gold> gold;
    bool goldKept{false}; // gold loss is on, but nobody was near enough to take it
    std::optional<Souls> souls;
    bool stress{false};   // stress rose
    Streak streak;
    std::optional<QuizResult> quiz;
};

// what every death costs under the settings, told on the first one
struct Rules
{
    std::int32_t skillCount{3}; // 0 with no skill loss
    std::size_t skillsTicked{18};
    bool loseLevels{true};
    std::optional<float> goldPercent;
    bool calm{true};
    bool fallBack{false}; // a deadly fall puts the player back on solid ground
    bool quiz{false};     // later deaths ask the patron's question
};

class Teller
{
  public:
    // a number from 0 to below the one given
    using Random = std::function<std::size_t(std::size_t)>;
    using Fills  = std::vector<std::pair<std::string_view, std::string_view>>;

    Teller(const Lore::File& a_lore, const Translation::Table& a_text, Random a_random);

    // who the player called to as they died, for the first death to ask; empty when the lore has none
    std::string Question();
    // empty when the opening has no lines, or the story cannot fit one box: the corner line stands in
    std::string Regular(const Death& a_death);
    // the first death's story with the rules woven in, split into as many boxes as it takes; empty as above
    std::vector<std::string> First(const Death& a_death, const Rules& a_rules);
    // the patron's challenge, then the question
    std::string Ask(Patron a_patron, std::string_view a_question);

  private:
    struct SkillParts
    {
        std::optional<std::string> lost;
        std::optional<std::string> levels;
        std::optional<std::string> nothing;
    };

    // a_sentence: the line starts a sentence, so its first letter is made a capital
    std::optional<std::string> Pick(std::string_view a_section, const Fills& a_fills = {}, double a_count = 1.0,
                                    bool a_sentence = true);

    std::string Words(std::int64_t a_number) const;
    std::string Join(const std::vector<std::string>& a_items) const;
    // a plural key's form for a_count, with {n} as a_number
    std::string Counted(Translation::Key a_key, double a_count, std::string_view a_number) const;
    std::string Count(std::size_t a_skills) const;
    std::string Amount(std::int32_t a_percent) const;
    std::string Who(const Rules& a_rules) const;
    std::optional<std::string> Rest(const Streak& a_streak) const;

    std::optional<std::string> Images(const Death& a_death);
    SkillParts Skills(const Death& a_death, bool a_named);
    std::vector<std::string> Spoils(const Death& a_death);
    std::optional<std::string> Closing(const Death& a_death);
    // the patron's reaction to the answer, and the answer when it is told
    std::vector<std::string> Verdict(const Death& a_death);
    std::vector<std::string> Spared(const QuizResult& a_result);

    const Lore::File& m_lore;
    const Translation::Table& m_text;
    Random m_random;
    // the line each section showed last, so it is not shown twice in a row
    std::map<std::string, std::size_t, std::less<>> m_last;
};
} // namespace DeathOfSkills::DeathStory
