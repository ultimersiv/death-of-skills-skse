#include "quiz.h"

#include <doctest/doctest.h>
#include <fstream>
#include <iterator>
#include <numeric>

#include "death-story.h"
#include "translation.h"

namespace
{
using namespace DeathOfSkills::Quiz;
namespace Lore = DeathOfSkills::Lore;

constexpr auto kQuiz{R"([Category Gods]
Akatosh / Auri-El
Arkay
Mara
Lorkhan / Shor / Shezarr
Dibella
[Deck Shared]
S1 | easy | Who is the god of time? | Akatosh | @Gods
S2 | easy | Whose hall is in Sovngarde? | Shor | @Gods
S3 | medium | Who is the god of love? | Mara | @Gods, -Dibella
S4 | hard | Name a colour. | Red | Blue, Green, Yellow
[Deck Akatosh]
A1 | easy | Akatosh is the god of? | Time | Love, Death, Mercy
A2 | easy | Who leads the Nine? | Akatosh | @Gods
A3 | medium | Second medium? | Yes | No, Maybe, Never
)"};

Decks Build(std::string_view a_text, std::vector<Problem>* a_problems = nullptr)
{
    std::vector<Problem> problems;
    auto decks = DeathOfSkills::Quiz::Build(Lore::Parse(a_text), problems);
    if (a_problems)
    {
        *a_problems = std::move(problems);
    }
    return decks;
}

const Question& Find(const Decks& a_decks, std::string_view a_id)
{
    for (const auto& deck : a_decks.decks)
    {
        for (const auto& question : deck)
        {
            if (question.id == a_id)
            {
                return question;
            }
        }
    }
    FAIL("no question ", a_id);
    return a_decks.decks[0][0];
}

constexpr std::size_t kAkatosh{1};

// "Accept the price", the first button of every row
std::size_t AcceptLength()
{
    using DeathOfSkills::Translation::Key;
    return DeathOfSkills::Translation::Defaults().Get(Key::kQuizAccept).size();
}

std::string ReadFile(const char* a_path)
{
    std::ifstream file{a_path, std::ios::binary};
    return {std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
}
} // namespace

TEST_CASE("a deck's questions take their wrong answers from categories, never another name of the right one")
{
    const auto decks = Build(kQuiz);
    CHECK(decks.decks[0].size() == 4);
    CHECK(decks.decks[kAkatosh].size() == 3);

    const auto& time = Find(decks, "S1");
    CHECK(time.answer == "Akatosh");
    CHECK(time.difficulty == Difficulty::kEasy);
    CHECK(time.wrong == std::vector<std::string>{"Arkay", "Mara", "Lorkhan", "Dibella"});

    // Shor's other names are Shor too, so Lorkhan is never a wrong answer to it
    CHECK(Find(decks, "S2").wrong == std::vector<std::string>{"Akatosh", "Arkay", "Mara", "Dibella"});
    // and one kept out stays out
    CHECK(Find(decks, "S3").wrong == std::vector<std::string>{"Akatosh", "Arkay", "Lorkhan"});
    CHECK(Find(decks, "S4").wrong == std::vector<std::string>{"Blue", "Green", "Yellow"});
}

TEST_CASE("a question with a mistake is left out and reported")
{
    std::vector<Problem> problems;
    const auto decks = Build("[Category Two]\nOne\nTwo\n"
                             "[Deck Shared]\n"
                             "X1 | easy | Fine? | Yes | No, Never, Nope\n"
                             "X1 | easy | Same id? | Yes | No, Never, Nope\n"
                             "X2 | sometimes | Bad difficulty? | Yes | No, Never, Nope\n"
                             "X3 | easy | Too few? | Yes | No\n"
                             "X4 | easy | Unknown category? | Yes | @Nowhere\n"
                             "X5 | easy | Missing parts | Yes\n"
                             "X6 | easy | Only the answer's names? | One | @Two, One\n"
                             "[Deck Sheogorath]\nX7 | easy | Unknown deck? | Yes | No, Never\n",
                             &problems);
    CHECK(decks.decks[0].size() == 1);
    REQUIRE(problems.size() == 7);
    CHECK(problems[0].reason == "has an id another question already has");
    CHECK(problems[6].section == "Deck Sheogorath");
}

TEST_CASE("the answers shown are the same each time a question is asked, the right one first")
{
    const auto decks     = Build(kQuiz);
    const auto& question = Find(decks, "S1");
    const auto answers   = Answers(question, AcceptLength());
    CHECK(answers.front() == "Akatosh");
    CHECK(answers.size() == question.wrong.size() + 1);
    CHECK(Answers(question, AcceptLength()) == answers);
}

TEST_CASE("long answers leave room for fewer, but never fewer than four")
{
    Question question;
    question.id        = "L1";
    question.answer    = std::string(30, 'a');
    question.wrong     = {std::string(30, 'b'), std::string(20, 'c'), std::string(25, 'd'), "Short"};
    const auto answers = Answers(question, AcceptLength());
    REQUIRE(answers.size() >= kMinAnswers);
    auto length = AcceptLength();
    for (const auto& answer : answers)
    {
        length += answer.size();
    }
    CHECK(length <= kLabelCharacters);

    question.wrong = {std::string(30, 'b'), std::string(30, 'c'), std::string(30, 'd')};
    CHECK(Answers(question, AcceptLength()).size() == kMinAnswers);
}

TEST_CASE("a pile deals every question once before any comes back, in an order its seed fixes")
{
    const auto decks = Build(kQuiz);
    State state;
    state.seed = 7;
    std::set<std::string> dealt;
    // the easy piles of Akatosh and the shared deck hold four questions between them
    for (int i = 0; i < 4; ++i)
    {
        const auto card = Deal(decks, state, kAkatosh, 1, {}, static_cast<std::uint32_t>(i * 7));
        REQUIRE(card);
        const auto& question = decks.decks[card->deck][card->index];
        CHECK(question.difficulty == Difficulty::kEasy);
        CHECK(dealt.insert(question.id).second);
    }

    // the same seed deals the same order
    State again;
    again.seed     = 7;
    State first    = again;
    const auto one = Deal(decks, first, kAkatosh, 1, {}, 3);
    const auto two = Deal(decks, again, kAkatosh, 1, {}, 3);
    REQUIRE(one);
    REQUIRE(two);
    CHECK(one->deck == two->deck);
    CHECK(one->index == two->index);
}

TEST_CASE("a spent pile is shuffled for a new pass, and a changed deck starts over")
{
    const auto decks = Build(kQuiz);
    State state;
    state.seed       = 3;
    const auto pile  = kAkatosh * kDifficulties + 1; // Akatosh's medium questions: only A3
    const auto first = Deal(decks, state, kAkatosh, 3, {}, 0);
    REQUIRE(first);
    const auto pass = state.piles[pile].pass;
    // shared medium has S3; dealing four times spends both piles at least once
    for (int i = 0; i < 4; ++i)
    {
        REQUIRE(Deal(decks, state, kAkatosh, 3, {}, static_cast<std::uint32_t>(i)));
    }
    CHECK(state.piles[pile].pass > pass);

    auto changed      = Build(std::string{kQuiz} + "A4 | medium | Another? | Yes | No, Maybe, Never\n");
    const auto before = state.piles[pile].pass;
    REQUIRE(Deal(changed, state, kAkatosh, 3, {}, 1));
    CHECK(state.piles[pile].pass > before);
}

TEST_CASE("questions asked this session are passed over, so a reload asks something else")
{
    const auto decks = Build(kQuiz);
    State saved;
    saved.seed = 11;

    State state      = saved;
    const auto first = Deal(decks, state, kAkatosh, 1, {}, 0);
    REQUIRE(first);
    const auto asked = decks.decks[first->deck][first->index].id;

    // the save from before the question comes back, but the session remembers it
    state             = saved;
    const auto second = Deal(decks, state, kAkatosh, 1, {asked}, 0);
    REQUIRE(second);
    CHECK(decks.decks[second->deck][second->index].id != asked);
}

TEST_CASE("the streak picks the difficulty, any with the streak off, and another patron's deck keeps its place")
{
    const auto decks = Build(kQuiz);
    State state;
    state.seed = 5;
    for (std::uint32_t roll = 0; roll < 6; ++roll)
    {
        const auto card = Deal(decks, state, kAkatosh, 5, {}, roll);
        REQUIRE(card);
        CHECK(decks.decks[card->deck][card->index].difficulty == Difficulty::kHard);
    }

    std::set<Difficulty> seen;
    for (std::uint32_t roll = 0; roll < 40; ++roll)
    {
        const auto card = Deal(decks, state, kAkatosh, 0, {}, roll * 13);
        REQUIRE(card);
        seen.insert(decks.decks[card->deck][card->index].difficulty);
    }
    CHECK(seen.size() == 3);

    // a patron with no deck of its own still gets the shared questions
    const auto other = Deal(decks, state, 2, 1, {}, 0);
    REQUIRE(other);
    CHECK(other->deck == kShared);
}

TEST_CASE("the piles' places survive the co-save, and a damaged record is refused")
{
    State state;
    state.seed              = 1234;
    state.piles[3].dealt    = 2;
    state.piles[3].pass     = 9;
    state.piles[3].checksum = 0xDEADBEEF;
    const auto decoded      = Decode(Encode(state));
    REQUIRE(decoded);
    CHECK(decoded->seed == 1234);
    CHECK(decoded->piles[3].dealt == 2);
    CHECK(decoded->piles[3].pass == 9);
    CHECK(decoded->piles[3].checksum == 0xDEADBEEF);

    auto data = Encode(state);
    data.pop_back();
    CHECK_FALSE(Decode(data));
}

TEST_CASE("every quiz record has the length the co-save reads")
{
    CHECK(Encode(State{}).size() == kStateWords);
}

TEST_CASE("an answer is judged right, wrong or accepted, and charged nothing, twice or once")
{
    CHECK(Judge(2, 2) == Outcome::kRight);
    CHECK(Judge(1, 2) == Outcome::kWrong);
    CHECK(Judge(0, 2) == Outcome::kAccepted);

    CHECK(Charges(Outcome::kRight) == 0);
    CHECK(Charges(Outcome::kWrong) == 2);
    CHECK(Charges(Outcome::kAccepted) == 1);

    CHECK_FALSE(Reveals(Outcome::kWrong, 0));
    CHECK(Reveals(Outcome::kWrong, 1));
    CHECK_FALSE(Reveals(Outcome::kAccepted, 1));
    CHECK(Reveals(Outcome::kAccepted, 2));
    CHECK_FALSE(Reveals(Outcome::kRight, 2));
}

TEST_CASE("the shipped questions all load, every deck has every difficulty, and every row of answers fits")
{
    std::vector<Problem> problems;
    const auto decks =
        DeathOfSkills::Quiz::Build(Lore::Parse(ReadFile("release/DeathOfSkills_Quiz_ENGLISH.txt")), problems);
    for (const auto& problem : problems)
    {
        INFO(problem.section, ": ", problem.line);
        CHECK(problem.reason.empty());
    }

    const auto kAccept = AcceptLength();
    for (std::size_t deck = 0; deck < kDecks; ++deck)
    {
        INFO(kDeckNames[deck]);
        std::set<Difficulty> difficulties;
        for (const auto& question : decks.decks[deck])
        {
            INFO(question.id);
            difficulties.insert(question.difficulty);
            const auto answers = Answers(question, kAccept);
            CHECK(answers.size() >= kMinAnswers);
            const auto length =
                std::accumulate(answers.begin(), answers.end(), kAccept,
                                [](std::size_t a_sum, const std::string& a_answer) { return a_sum + a_answer.size(); });
            CHECK(length <= kLabelCharacters);
        }
        CHECK(difficulties.size() == kDifficulties);
    }
}

TEST_CASE("each patron's deck follows the shared one in the patrons' own order")
{
    namespace DeathStory = DeathOfSkills::DeathStory;
    for (std::int32_t i = 0; i < DeathStory::kPatronCount; ++i)
    {
        CHECK(kDeckNames[static_cast<std::size_t>(i) + 1] == DeathStory::SectionName(*DeathStory::FromIndex(i)));
    }
}
