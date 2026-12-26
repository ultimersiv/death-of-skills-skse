#include "quiz.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <numeric>
#include <random>

namespace
{
using namespace DeathOfSkills::Quiz;

constexpr std::string_view kCategoryPrefix{"Category "};
constexpr std::string_view kDeckPrefix{"Deck "};

std::string_view Trim(std::string_view a_text)
{
    const auto first = a_text.find_first_not_of(" \t");
    if (first == std::string_view::npos)
    {
        return {};
    }
    return a_text.substr(first, a_text.find_last_not_of(" \t") - first + 1);
}

std::vector<std::string> Split(std::string_view a_text, char a_separator)
{
    std::vector<std::string> parts;
    while (true)
    {
        const auto at = a_text.find(a_separator);
        parts.emplace_back(Trim(a_text.substr(0, at)));
        if (at == std::string_view::npos)
        {
            return parts;
        }
        a_text.remove_prefix(at + 1);
    }
}

bool Same(std::string_view a_left, std::string_view a_right)
{
    return std::ranges::equal(
        a_left, a_right, [](char a_l, char a_r)
        { return std::tolower(static_cast<unsigned char>(a_l)) == std::tolower(static_cast<unsigned char>(a_r)); });
}

bool Names(const std::vector<std::string>& a_figure, std::string_view a_name)
{
    return std::ranges::any_of(a_figure, [&](const std::string& a_alias) { return Same(a_alias, a_name); });
}

std::optional<Difficulty> ParseDifficulty(std::string_view a_text)
{
    if (Same(a_text, "easy"))
    {
        return Difficulty::kEasy;
    }
    if (Same(a_text, "medium"))
    {
        return Difficulty::kMedium;
    }
    if (Same(a_text, "hard"))
    {
        return Difficulty::kHard;
    }
    return std::nullopt;
}

using Categories = std::map<std::string, std::vector<std::vector<std::string>>, std::less<>>;

// the wrong answers a question may show, or why it has too few
std::optional<std::vector<std::string>> Wrong(const std::string& a_answer, std::string_view a_spec,
                                              const Categories& a_categories, std::string& a_reason)
{
    std::vector<std::vector<std::string>> figures;
    std::vector<std::string> keptOut;
    for (const auto& token : Split(a_spec, ','))
    {
        if (token.empty())
        {
            continue;
        }
        if (token.starts_with('@'))
        {
            const auto category = a_categories.find(Trim(std::string_view{token}.substr(1)));
            if (category == a_categories.end())
            {
                a_reason = "names an unknown category: " + token;
                return std::nullopt;
            }
            figures.insert(figures.end(), category->second.begin(), category->second.end());
        }
        else if (token.starts_with('-'))
        {
            keptOut.emplace_back(Trim(std::string_view{token}.substr(1)));
        }
        else
        {
            figures.push_back(Split(token, '/'));
        }
    }

    std::vector<std::string> wrong;
    for (const auto& figure : figures)
    {
        // another name for the right answer, or one kept out, would be a right answer marked wrong
        if (Names(figure, a_answer) ||
            std::ranges::any_of(keptOut, [&](const std::string& a_name) { return Names(figure, a_name); }))
        {
            continue;
        }
        const auto& shown = figure.front();
        if (!shown.empty() && shown.size() <= kAnswerCharacters &&
            std::ranges::none_of(wrong, [&](const std::string& a_name) { return Same(a_name, shown); }))
        {
            wrong.push_back(shown);
        }
    }
    if (wrong.size() + 1 < kMinAnswers)
    {
        a_reason = "has fewer than " + std::to_string(kMinAnswers - 1) + " wrong answers to show";
        return std::nullopt;
    }
    return wrong;
}

std::optional<Question> ParseQuestion(std::string_view a_line, const Categories& a_categories, std::string& a_reason)
{
    const auto parts = Split(a_line, '|');
    if (parts.size() != 5)
    {
        a_reason = "is not id | difficulty | question | answer | wrong answers";
        return std::nullopt;
    }

    Question question;
    question.id      = parts[0];
    const auto level = ParseDifficulty(parts[1]);
    question.text    = parts[2];
    question.answer  = parts[3];
    if (question.id.empty() || !level || question.text.empty() || question.answer.empty())
    {
        a_reason = "lacks an id, a difficulty of easy, medium or hard, a question or an answer";
        return std::nullopt;
    }
    if (question.text.size() > kQuestionCharacters || question.answer.size() > kAnswerCharacters)
    {
        a_reason = "has a question or an answer too long for the box";
        return std::nullopt;
    }
    question.difficulty = *level;

    auto wrong = Wrong(question.answer, parts[4], a_categories, a_reason);
    if (!wrong)
    {
        return std::nullopt;
    }
    question.wrong = std::move(*wrong);
    return question;
}

// a pile's questions in a fixed order, so the shuffle depends only on the seed and the pass
std::vector<std::size_t> PileCards(const Decks& a_decks, std::size_t a_pile)
{
    const auto& deck = a_decks.decks[a_pile / kDifficulties];
    std::vector<std::size_t> cards;
    for (std::size_t i = 0; i < deck.size(); ++i)
    {
        if (static_cast<std::size_t>(deck[i].difficulty) == a_pile % kDifficulties)
        {
            cards.push_back(i);
        }
    }
    std::ranges::sort(cards, [&](std::size_t a_l, std::size_t a_r) { return deck[a_l].id < deck[a_r].id; });
    return cards;
}

std::uint32_t Checksum(const Decks& a_decks, std::size_t a_pile, const std::vector<std::size_t>& a_cards)
{
    std::string ids;
    for (const auto card : a_cards)
    {
        ids += a_decks.decks[a_pile / kDifficulties][card].id;
        ids += '\n';
    }
    return Hash(ids);
}

// Fisher-Yates on mt19937's numbers, which the standard fixes, so an order is the same on every machine
template <class T>
void Shuffle(std::vector<T>& a_items, std::uint32_t a_seed)
{
    std::mt19937 engine{a_seed};
    for (auto i = a_items.size(); i > 1; --i)
    {
        std::swap(a_items[i - 1], a_items[engine() % i]);
    }
}

std::vector<std::size_t> Order(const Decks& a_decks, const State& a_state, std::size_t a_pile)
{
    auto cards = PileCards(a_decks, a_pile);
    Shuffle(cards, a_state.seed ^ Hash(std::to_string(a_pile)) ^ (a_state.piles[a_pile].pass * 0x9E3779B9u));
    return cards;
}

// a pile whose questions changed starts over in a new order
void Refresh(const Decks& a_decks, State& a_state, std::size_t a_pile)
{
    auto& pile          = a_state.piles[a_pile];
    const auto checksum = Checksum(a_decks, a_pile, PileCards(a_decks, a_pile));
    if (pile.checksum != checksum)
    {
        pile.checksum = checksum;
        pile.dealt    = 0;
        ++pile.pass;
    }
}
// the patron's and the shared deck's piles of the difficulty a_tier asks for, or of any difficulty when those are empty
std::vector<std::size_t> PilesFor(const Decks& a_decks, std::size_t a_deck, std::uint32_t a_tier)
{
    const auto band   = a_tier <= 2 ? 0u : (a_tier <= 4 ? 1u : 2u);
    const auto wanted = [&](std::size_t a_difficulty) { return a_tier == 0 || a_difficulty == band; };

    std::vector<std::size_t> piles;
    for (const auto anyDifficulty : {false, true})
    {
        for (const auto deck : {a_deck, kShared})
        {
            for (std::size_t difficulty = 0; difficulty < kDifficulties; ++difficulty)
            {
                const auto pile = deck * kDifficulties + difficulty;
                if ((anyDifficulty || wanted(difficulty)) && !PileCards(a_decks, pile).empty() &&
                    !std::ranges::contains(piles, pile))
                {
                    piles.push_back(pile);
                }
            }
        }
        if (!piles.empty())
        {
            break;
        }
    }
    return piles;
}

// the cards each pile has left to deal this pass
std::vector<std::size_t> Left(const Decks& a_decks, const State& a_state, const std::vector<std::size_t>& a_piles)
{
    std::vector<std::size_t> left;
    for (const auto pile : a_piles)
    {
        const auto size  = PileCards(a_decks, pile).size();
        const auto dealt = static_cast<std::size_t>(a_state.piles[pile].dealt);
        left.push_back(size > dealt ? size - dealt : 0);
    }
    return left;
}

// the cards each pile has left that were not asked this session
std::vector<std::size_t> Unasked(const Decks& a_decks, const State& a_state, const std::vector<std::size_t>& a_piles,
                                 const std::set<std::string>& a_asked)
{
    std::vector<std::size_t> left;
    for (const auto pile : a_piles)
    {
        const auto order = Order(a_decks, a_state, pile);
        const auto& deck = a_decks.decks[pile / kDifficulties];
        left.push_back(static_cast<std::size_t>(std::count_if(
            order.begin() + static_cast<std::ptrdiff_t>(
                                (std::min)(order.size(), static_cast<std::size_t>(a_state.piles[pile].dealt))),
            order.end(), [&](std::size_t a_card) { return !a_asked.contains(deck[a_card].id); })));
    }
    return left;
}

// a pile picked in proportion to the cards it has left
std::size_t PickPile(const std::vector<std::size_t>& a_left, std::uint32_t a_roll)
{
    auto roll = a_roll % std::accumulate(a_left.begin(), a_left.end(), std::size_t{0});
    std::size_t pick{0};
    while (roll >= a_left[pick])
    {
        roll -= a_left[pick];
        ++pick;
    }
    return pick;
}
} // namespace

bool DeathOfSkills::Quiz::Decks::Empty() const
{
    return std::ranges::all_of(decks, [](const std::vector<Question>& a_deck) { return a_deck.empty(); });
}

DeathOfSkills::Quiz::Decks DeathOfSkills::Quiz::Build(const Lore::File& a_file, std::vector<Problem>& a_problems)
{
    Categories categories;
    for (const auto& [name, lines] : a_file.sections)
    {
        if (!name.starts_with(kCategoryPrefix))
        {
            continue;
        }
        auto& figures = categories[name.substr(kCategoryPrefix.size())];
        for (const auto& line : lines)
        {
            figures.push_back(Split(line, '/'));
        }
    }

    Decks decks;
    std::set<std::string> ids;
    for (const auto& [name, lines] : a_file.sections)
    {
        if (name.starts_with(kCategoryPrefix))
        {
            continue;
        }
        const auto deck = name.starts_with(kDeckPrefix) ? std::ranges::find(kDeckNames, name.substr(kDeckPrefix.size()))
                                                        : kDeckNames.end();
        if (deck == kDeckNames.end())
        {
            a_problems.push_back({name, {}, "is not a section this version knows"});
            continue;
        }

        auto& questions = decks.decks[static_cast<std::size_t>(deck - kDeckNames.begin())];
        for (const auto& line : lines)
        {
            std::string reason;
            auto question = ParseQuestion(line, categories, reason);
            if (question && !ids.insert(question->id).second)
            {
                reason = "has an id another question already has";
                question.reset();
            }
            if (!question)
            {
                a_problems.push_back({name, line, reason});
                continue;
            }
            questions.push_back(std::move(*question));
        }
    }
    return decks;
}

std::vector<std::uint32_t> DeathOfSkills::Quiz::Encode(const State& a_state)
{
    std::vector<std::uint32_t> data{a_state.seed};
    for (const auto& pile : a_state.piles)
    {
        data.push_back(static_cast<std::uint32_t>(pile.dealt) | (static_cast<std::uint32_t>(pile.pass) << 16));
        data.push_back(pile.checksum);
    }
    return data;
}

std::optional<DeathOfSkills::Quiz::State> DeathOfSkills::Quiz::Decode(std::span<const std::uint32_t> a_data)
{
    if (a_data.size() != kStateWords)
    {
        return std::nullopt;
    }
    State state;
    state.seed = a_data[0];
    for (std::size_t i = 0; i < kPiles; ++i)
    {
        state.piles[i].dealt    = static_cast<std::uint16_t>(a_data[1 + i * 2] & 0xFFFF);
        state.piles[i].pass     = static_cast<std::uint16_t>(a_data[1 + i * 2] >> 16);
        state.piles[i].checksum = a_data[2 + i * 2];
    }
    return state;
}

std::optional<DeathOfSkills::Quiz::Card> DeathOfSkills::Quiz::Deal(const Decks& a_decks, State& a_state,
                                                                   std::size_t a_deck, std::uint32_t a_tier,
                                                                   const std::set<std::string>& a_asked,
                                                                   std::uint32_t a_roll)
{
    const auto piles = PilesFor(a_decks, a_deck, a_tier);
    if (piles.empty())
    {
        return std::nullopt;
    }

    for (const auto pile : piles)
    {
        Refresh(a_decks, a_state, pile);
    }
    auto left = Left(a_decks, a_state, piles);
    // a spent pile waits for the others, so no question comes back before every one of its difficulty was asked
    if (std::ranges::all_of(left, [](std::size_t a_left) { return a_left == 0; }))
    {
        for (const auto pile : piles)
        {
            a_state.piles[pile].dealt = 0;
            ++a_state.piles[pile].pass;
        }
        left = Left(a_decks, a_state, piles);
    }

    // a pile with questions not yet asked this session comes first, so a reload never asks one again while others wait
    const auto unasked = Unasked(a_decks, a_state, piles, a_asked);
    const auto any     = std::ranges::any_of(unasked, [](std::size_t a_count) { return a_count > 0; });
    const auto pile    = piles[PickPile(any ? unasked : left, a_roll)];
    const auto deck    = pile / kDifficulties;
    const auto order   = Order(a_decks, a_state, pile);
    auto& state        = a_state.piles[pile];
    // past the cards already asked this session; if every card left was, the next one is asked again anyway
    for (auto at = state.dealt; at < order.size(); ++at)
    {
        if (!a_asked.contains(a_decks.decks[deck][order[at]].id))
        {
            state.dealt = static_cast<std::uint16_t>(at + 1);
            return Card{deck, order[at]};
        }
    }
    const auto card = order[state.dealt];
    ++state.dealt;
    return Card{deck, card};
}

std::vector<std::string> DeathOfSkills::Quiz::Answers(const Question& a_question, std::size_t a_reserved)
{
    auto candidates = a_question.wrong;
    Shuffle(candidates, Hash(a_question.id));

    std::vector<std::string> answers{a_question.answer};
    auto used = a_reserved + a_question.answer.size();
    for (const auto& candidate : candidates)
    {
        if (answers.size() >= kMaxAnswers)
        {
            break;
        }
        if (used + candidate.size() <= kLabelCharacters)
        {
            answers.push_back(candidate);
            used += candidate.size();
        }
    }

    // too few fit: add the shortest anyway, up to kMinAnswers
    std::ranges::stable_sort(candidates,
                             [](const std::string& a_l, const std::string& a_r) { return a_l.size() < a_r.size(); });
    for (const auto& candidate : candidates)
    {
        if (answers.size() >= kMinAnswers)
        {
            break;
        }
        if (!std::ranges::contains(answers, candidate))
        {
            answers.push_back(candidate);
        }
    }
    return answers;
}

DeathOfSkills::Quiz::Outcome DeathOfSkills::Quiz::Judge(std::size_t a_button, std::size_t a_rightButton)
{
    if (a_button == 0)
    {
        return Outcome::kAccepted;
    }
    return a_button == a_rightButton ? Outcome::kRight : Outcome::kWrong;
}

std::int32_t DeathOfSkills::Quiz::Charges(Outcome a_outcome)
{
    switch (a_outcome)
    {
        case Outcome::kRight:
            return 0;
        case Outcome::kWrong:
            return 2;
        default:
            return 1;
    }
}

bool DeathOfSkills::Quiz::Reveals(Outcome a_outcome, std::int32_t a_mode)
{
    switch (a_outcome)
    {
        case Outcome::kWrong:
            return a_mode >= 1;
        case Outcome::kAccepted:
            return a_mode >= 2;
        default:
            return false;
    }
}

std::uint32_t DeathOfSkills::Quiz::Hash(std::string_view a_text)
{
    // FNV-1a
    std::uint32_t hash{2166136261u};
    for (const auto c : a_text)
    {
        hash ^= static_cast<unsigned char>(c);
        hash *= 16777619u;
    }
    return hash;
}
