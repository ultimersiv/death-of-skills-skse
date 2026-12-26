#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "lore.h"

namespace DeathOfSkills::Quiz
{
enum class Difficulty : std::uint8_t
{
    kEasy,
    kMedium,
    kHard,
};
inline constexpr std::size_t kDifficulties{3};

// a row of seven buttons with short labels still fits the screen (tested in game: ten long ones ran off it)
inline constexpr std::size_t kMaxAnswers{6};
// a guess among four costs on average half again what accepting does
inline constexpr std::size_t kMinAnswers{4};
// all the labels of a row together, "Accept the price" included, so the row fits
inline constexpr std::size_t kLabelCharacters{110};
inline constexpr std::size_t kAnswerCharacters{30};
inline constexpr std::size_t kQuestionCharacters{220};

// the shared deck, then one per patron in the ini's order
inline constexpr std::size_t kDecks{6};
inline constexpr std::size_t kShared{0};
inline constexpr std::array<std::string_view, kDecks> kDeckNames{"Shared", "Akatosh",       "Arkay",
                                                                 "Tsun",   "Hermaeus Mora", "Sanguine"};

struct Question
{
    std::string id;
    Difficulty difficulty{Difficulty::kEasy};
    std::string text;
    std::string answer;
    // the wrong answers it may show: its own and its categories', without the answer's other names or those kept out
    std::vector<std::string> wrong;
};

struct Decks
{
    std::array<std::vector<Question>, kDecks> decks;

    bool Empty() const;
};

struct Problem
{
    std::string section;
    std::string line;
    std::string reason;
};

// [Category Name] sections hold one figure a line, its names split by /; [Deck Name] sections one question a line:
// id | easy, medium or hard | question | answer | wrong answers, split by commas: @Category, a name, or -Name kept out
Decks Build(const Lore::File& a_file, std::vector<Problem>& a_problems);

// a pile is one deck's questions of one difficulty, dealt in a shuffled order that a seed and the pass fix
inline constexpr std::size_t kPiles{kDecks * kDifficulties};

struct Pile
{
    std::uint16_t dealt{0};
    std::uint16_t pass{0};
    std::uint32_t checksum{0}; // of the pile's questions, so a changed deck starts a fresh pass
};

// a character's place in every pile, for the co-save
struct State
{
    std::uint32_t seed{0}; // 0 until the first question
    std::array<Pile, kPiles> piles{};
};

// the length of every record Encode writes
inline constexpr std::size_t kStateWords{1 + kPiles * 2};
std::vector<std::uint32_t> Encode(const State& a_state);
std::optional<State> Decode(std::span<const std::uint32_t> a_data);

struct Card
{
    std::size_t deck;
    std::size_t index;
};

// the next question from a_deck (a patron's) and the shared deck, of the difficulty a_tier asks for: 1 and 2 easy,
// 3 and 4 medium, 5 hard, 0 (no streak) any. A pile with cards left is picked in proportion to them by a_roll; a
// card asked this session (a_asked) is passed over, so a reload never asks the same one again. Nullopt with no
// questions at all
std::optional<Card> Deal(const Decks& a_decks, State& a_state, std::size_t a_deck, std::uint32_t a_tier,
                         const std::set<std::string>& a_asked, std::uint32_t a_roll);

// the right answer, then as many wrong ones as fit kLabelCharacters after a_reserved; the same ones every time,
// so seeing a question twice gives nothing away
std::vector<std::string> Answers(const Question& a_question, std::size_t a_reserved);

enum class Outcome
{
    kRight,
    kWrong,
    kAccepted,
};

// button 0 is "Accept the price", then the answers as shown
Outcome Judge(std::size_t a_button, std::size_t a_rightButton);
// how many times the death's price is charged
std::int32_t Charges(Outcome a_outcome);
// a_mode: 0 never, 1 after a wrong answer, 2 after a wrong answer or accepting
bool Reveals(Outcome a_outcome, std::int32_t a_mode);

std::uint32_t Hash(std::string_view a_text);
} // namespace DeathOfSkills::Quiz
