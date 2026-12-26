#include "recovery.h"

#include "pch.h"

#include <deque>
#include <random>
#include <set>

#include "config.h"
#include "death-story.h"
#include "dragons.h"
#include "enemies.h"
#include "falls.h"
#include "forms.h"
#include "gold.h"
#include "health.h"
#include "knockdown.h"
#include "language.h"
#include "magic.h"
#include "message-box.h"
#include "notification-text.h"
#include "notification.h"
#include "recovery-timeline.h"
#include "skills.h"
#include "streak.h"
#include "stress-and-fear.h"

namespace
{
namespace Config        = DeathOfSkills::Config;
namespace DeathStory    = DeathOfSkills::DeathStory;
namespace Dragons       = DeathOfSkills::Dragons;
namespace Enemies       = DeathOfSkills::Enemies;
namespace Falls         = DeathOfSkills::Falls;
namespace Forms         = DeathOfSkills::Forms;
namespace Gold          = DeathOfSkills::Gold;
namespace Health        = DeathOfSkills::Health;
namespace Knockdown     = DeathOfSkills::Knockdown;
namespace Language      = DeathOfSkills::Language;
namespace Magic         = DeathOfSkills::Magic;
namespace Message       = DeathOfSkills::NotificationText;
namespace Quiz          = DeathOfSkills::Quiz;
namespace Boxes         = DeathOfSkills::Boxes;
namespace Recovery      = DeathOfSkills::Recovery;
namespace SkillLoss     = DeathOfSkills::SkillLoss;
namespace Skills        = DeathOfSkills::Skills;
namespace Streak        = DeathOfSkills::Streak;
namespace StressAndFear = DeathOfSkills::StressAndFear;
using DeathOfSkills::Translation::Key;
using DeathStory::Patron;

// the order the first death offers them in
constexpr std::array kAskOrder{Patron::kAkatosh, Patron::kArkay, Patron::kTsun, Patron::kHermaeusMora,
                               Patron::kSanguine};

// main thread only
Recovery::Timeline g_timeline;

// the menu reads it from the render thread
std::atomic<std::uint32_t> g_deaths{0};
// full sleeps since the last death of the streak
std::atomic<std::uint32_t> g_sleeps{0};

// bumped on every load, so a death caught before it does nothing after
std::atomic<std::uint64_t> g_generation{0};
// the generation a caught death belongs to, plus one, until the player's update handles it; the callback can fire
// for several hits first, and SKSE tasks were seen running off the main thread
std::atomic<std::uint64_t> g_pending{0};
// who landed the blow, by form ID, since they may be dead and gone from memory by the time the player's update runs
std::atomic<RE::FormID> g_killer{0};

// who brought this character back, -1 before they chose; the menu reads and sets it from the render thread
std::atomic<std::int32_t> g_patron{-1};
// a game was started or loaded this session, so there is a character to have a patron
std::atomic<bool> g_inGame{false};

// what a death cost, told once the player is back on their feet: a notice posted as the knockdown starts is lost
struct ToTell
{
    std::string line;  // the corner message
    DeathStory::Death story;
    bool first{false}; // the first death this character has had explained
};

// main thread only
std::optional<ToTell> g_toTell;
// set once the player is up, so the death can be told as soon as nothing else holds it
bool g_tellWhenFree{false};
// the first death's question is on screen, so who to tell it as is not known yet
bool g_asking{false};
// a story longer than one box goes on in the next, shown one after another: the game shows the last one queued first
std::deque<std::string> g_boxes;
bool g_explained{false};
// the ethereal look waits for a fall's move back to land; a knockdown there pushed the player off the ledge again
bool g_etherealAfterMove{false};
// ethereal takes no fall damage, so while it lasts landing from a long fall puts the player back instead
bool g_ethereal{false};

// this character's place in every pile of questions, kept in the co-save
Quiz::State g_quizPlace;
// questions asked since the game started, whatever was loaded since, so a reload never asks the same one again
std::set<std::string> g_asked;

std::uint32_t Roll()
{
    static std::mt19937 engine{std::random_device{}()};
    return engine();
}

bool QuizOn()
{
    return Config::quiz.GetValue() && !Language::Quiz().Empty();
}

void Notify(const std::string& a_text)
{
    if (Config::notify.GetValue())
    {
        DeathOfSkills::ShowNotification(a_text.c_str());
    }
}

DeathStory::Teller& Teller()
{
    static DeathStory::Teller teller{Language::Lore(), Language::Text(),
                                     [engine = std::mt19937{std::random_device{}()}](std::size_t a_count) mutable
                                     { return std::uniform_int_distribution<std::size_t>{0, a_count - 1}(engine); }};
    return teller;
}

Key PatronKey(Patron a_patron)
{
    switch (a_patron)
    {
        case Patron::kAkatosh:
        default:
            return Key::kPatronAkatosh;
        case Patron::kArkay:
            return Key::kPatronArkay;
        case Patron::kTsun:
            return Key::kPatronTsun;
        case Patron::kHermaeusMora:
            return Key::kPatronHermaeusMora;
        case Patron::kSanguine:
            return Key::kPatronSanguine;
    }
}

// the patron a story is told as: the character's, else the ini's, else the fallback
Patron StoryPatron()
{
    if (const auto chosen = DeathStory::FromIndex(g_patron.load()))
    {
        return *chosen;
    }
    return Config::DefaultPatron().value_or(DeathStory::kFallbackPatron);
}

// at the blow, while the game stands still in the box: who did the player call to as they died
void AskPatron()
{
    const auto question = Teller().Question();
    if (question.empty())
    {
        logs::warn("the lore has no [Patron Question], so the patron is not asked");
        return;
    }

    std::vector<std::string> buttons;
    for (const auto patron : kAskOrder)
    {
        buttons.emplace_back(Language::Text().Get(PatronKey(patron)));
    }
    g_asking = Boxes::Ask(question, buttons,
                          [](std::size_t a_button)
                          {
                              g_asking = false;
                              if (a_button < kAskOrder.size())
                              {
                                  const auto patron = kAskOrder[a_button];
                                  g_patron          = static_cast<std::int32_t>(patron);
                                  logs::info("patron chosen: {}", DeathStory::SectionName(patron));
                              }
                          });
}

// only a character who has not chosen is asked, with [FirstDeath] on and no patron set in the ini, and only when a
// story will tell the answer: an old save already explained, with stories off, never shows a patron
void AskPatronIfUnknown(bool a_first)
{
    if (g_patron.load() < 0 && Config::firstDeath.GetValue() && !Config::DefaultPatron() &&
        (a_first || Config::popup.GetValue()))
    {
        AskPatron();
    }
}

void Tell()
{
    auto toTell = std::move(*g_toTell);
    g_toTell.reset();
    toTell.story.patron = StoryPatron();

    // the first death is explained whether or not every death tells a story
    if (toTell.first)
    {
        auto rules = Config::FirstDeathRules();
        rules.quiz = QuizOn();
        auto boxes = Teller().First(toTell.story, rules);
        if (!boxes.empty())
        {
            logs::info("explaining the first death in {} boxes", boxes.size());
            std::ranges::move(boxes, std::back_inserter(g_boxes));
            return;
        }
        logs::warn("the lore cannot explain the first death, so it is told as any other and not explained later");
    }

    if (Config::popup.GetValue())
    {
        auto text = Teller().Regular(toTell.story);
        if (!text.empty())
        {
            g_boxes.push_back(std::move(text));
            return;
        }
        logs::warn("the lore cannot tell this death, so the corner says what it cost");
        DeathOfSkills::ShowNotification(toTell.line.c_str());
        return;
    }
    Notify(toTell.line);
}

void ShowNextBox()
{
    auto text = std::move(g_boxes.front());
    g_boxes.pop_front();
    if (!Boxes::Show(text))
    {
        g_boxes.clear();
    }
}

struct Lost
{
    std::vector<Message::Loss> losses;
    std::vector<DeathStory::Skill> story;
};

Lost LoseSkills(RE::PlayerCharacter* a_player, std::int32_t a_multiplier)
{
    const auto skills = Skills::Read(a_player);

    std::string before;
    for (const auto& skill : skills)
    {
        before += std::format("{}{} {} ({:.0f}%){}", before.empty() ? "" : ", ", Skills::Name(skill.index), skill.level,
                              SkillLoss::Progress(skill) * 100.0f, skill.enabled ? "" : " (excluded)");
    }
    logs::info("skills before: {}", before);

    const auto changes = SkillLoss::Compute(skills, Config::LossSettings(), a_multiplier);
    Skills::Apply(a_player, changes);

    Lost lost;
    for (const auto& change : changes)
    {
        const auto* name   = Skills::Name(change.index);
        const auto percent = (change.from - change.to) * 100.0f;
        lost.losses.push_back({name, percent, change.levelLost});

        const auto skill = std::ranges::find(skills, change.index, &SkillLoss::Skill::index);
        const auto level = skill == skills.end() ? 0 : static_cast<std::int32_t>(skill->level);
        lost.story.push_back({name, change.index, percent, change.levelLost, change.levelLost ? level - 1 : level});
    }
    return lost;
}

DeathStory::Streak StreakFor(std::uint32_t a_deaths, std::int32_t a_multiplier, std::int32_t a_skillCount)
{
    // a streak only widens the skill loss and raises the gold, so with neither it changes nothing worth telling
    const auto widens = a_skillCount > 0 && static_cast<std::size_t>(a_skillCount) < Config::SkillsTicked();
    DeathStory::Streak streak;
    streak.on    = Config::StreakOn() && (widens || Config::GoldPercent() > 0.0f);
    streak.atMax = streak.on && a_multiplier >= Config::StreakMax();
    if (Config::resetOnSleep.GetValue())
    {
        streak.sleepHours   = Config::MinSleepHours();
        streak.sleepsNeeded = Config::SleepsNeeded();
    }
    streak.cure = Config::resetOnCure.GetValue();
    if (a_skillCount > 0)
    {
        const auto next   = Streak::Multiplier(a_deaths + 1, Config::StreakMax());
        streak.nextSkills = static_cast<std::int32_t>((
            std::min)(static_cast<std::size_t>(a_skillCount) * static_cast<std::size_t>(next), Config::SkillsTicked()));
    }
    return streak;
}

// who a death's price goes to, fixed at the blow: combat stops right after, and with it whether anyone may take it
struct Blow
{
    std::uint32_t deaths;
    std::int32_t multiplier;
    bool first;
    bool fall;
    RE::ActorHandle taker;  // the nearest enemy who may take the gold
    RE::ActorHandle dragon; // the killer, when a dragon that may take dragon souls
};

// a death whose price waits on the quiz; never saved, so a load drops it with the death it belongs to
struct Unpaid
{
    Blow blow;
    bool asked{false};
    std::size_t rightButton{0};
    std::string id;
    std::string answer;
};

// main thread only
std::optional<Unpaid> g_unpaid;

// what one death took
struct Cost
{
    std::uint32_t deaths;
    std::int32_t multiplier;
    bool fall;
    Lost lost;
    std::optional<StressAndFear::Change> stress;
    std::optional<Gold::Taken> gold;
    bool goldKept{false}; // gold loss is on, but nobody who could take it was near
    std::int32_t souls{0};
    std::string dragon;
    bool dragonTookGold{false};
    std::int32_t charges{1}; // a wrong answer charges twice
};

// a second charge of a wrong answer goes deeper into the same skills: one line each, with all it lost
void Merge(Lost& a_into, const Lost& a_more)
{
    for (std::size_t i = 0; i < a_more.story.size(); ++i)
    {
        const auto& skill = a_more.story[i];
        const auto at     = std::ranges::find(a_into.story, skill.index, &DeathStory::Skill::index);
        if (at == a_into.story.end())
        {
            a_into.story.push_back(skill);
            a_into.losses.push_back(a_more.losses[i]);
            continue;
        }

        auto& loss = a_into.losses[static_cast<std::size_t>(at - a_into.story.begin())];
        at->percent += skill.percent;
        loss.percent += a_more.losses[i].percent;
        at->levelLost  = at->levelLost || skill.levelLost;
        loss.levelLost = at->levelLost;
        at->level      = skill.level;
    }
}

std::string NameOf(RE::Actor* a_actor)
{
    const auto* name = a_actor->GetDisplayFullName();
    return name && *name ? name : std::string{Language::Text().Get(Key::kDeathUnknownTaker)};
}

// the price charged a_times over: a wrong answer pays twice, a right one not at all
Cost Charge(RE::PlayerCharacter* a_player, const Blow& a_blow, std::int32_t a_times)
{
    Cost cost{a_blow.deaths, a_blow.multiplier, a_blow.fall};
    cost.charges  = a_times;
    cost.goldKept = Config::GoldPercent() > 0.0f && !a_blow.taker;
    // only the living take anything: one killed meanwhile, which only a mod that unpauses menus allows, takes nothing
    const auto taker  = a_blow.taker.get();
    const auto dragon = a_blow.dragon.get();
    const auto lives  = [](const RE::NiPointer<RE::Actor>& a_actor) { return a_actor && !a_actor->IsDead(); };

    for (std::int32_t i = 0; i < a_times; ++i)
    {
        Merge(cost.lost, LoseSkills(a_player, a_blow.multiplier));
        if (const auto stress = StressAndFear::AddStress(Config::StressPerDeath()))
        {
            cost.stress = StressAndFear::Change{cost.stress ? cost.stress->before : stress->before, stress->after};
        }
        if (Config::GoldPercent() > 0.0f && lives(taker))
        {
            if (const auto gold = Gold::Take(a_player, *taker, Config::GoldPercent(), a_blow.multiplier))
            {
                cost.gold = cost.gold ? Gold::Taken{cost.gold->amount + gold->amount, gold->taker, gold->item} : *gold;
            }
        }
        if (lives(dragon))
        {
            cost.souls += Dragons::TakeSouls(a_player, dragon.get(), Config::SoulsPerDeath());
        }
    }

    if (cost.souls > 0)
    {
        cost.dragon         = NameOf(dragon.get());
        cost.dragonTookGold = cost.gold && taker == dragon;
    }
    return cost;
}

// a right answer: what the death would have taken, for the story to say it was spared
void Spare(RE::PlayerCharacter* a_player, const Blow& a_blow, DeathStory::QuizResult& a_result)
{
    for (const auto& change : SkillLoss::Compute(Skills::Read(a_player), Config::LossSettings(), a_blow.multiplier))
    {
        a_result.sparedSkills.emplace_back(Skills::Name(change.index));
    }
    if (const auto taker = a_blow.taker.get(); taker && Config::GoldPercent() > 0.0f)
    {
        a_result.sparedTaker = NameOf(taker.get());
    }
    const auto souls = a_player->AsActorValueOwner()->GetActorValue(RE::ActorValue::kDragonSouls);
    if (const auto dragon = a_blow.dragon.get(); dragon && souls >= 1.0f)
    {
        a_result.sparedDragon = NameOf(dragon.get());
    }
}

// the death as the corner line says it and as the story tells it
ToTell Describe(const Cost& a_cost, bool a_first, std::optional<DeathStory::QuizResult> a_result = std::nullopt)
{
    const auto& text = Language::Text();
    Message::Death line{a_cost.lost.losses, std::nullopt, std::nullopt, a_cost.deaths};
    ToTell toTell;
    toTell.first = a_first;
    auto& story  = toTell.story;
    story.deaths = a_cost.deaths;
    story.fall   = a_cost.fall;
    story.quiz   = std::move(a_result);

    const auto settings = Config::LossSettings();
    // charged twice, a skill lost twice the share
    story.lossPercent =
        (std::min)(SkillLoss::kMaxPercent, SkillLoss::Percent(settings) * (std::max)(a_cost.charges, 1));
    story.lossOn = Config::FirstDeathRules().skillCount > 0;
    story.skills = a_cost.lost.story;

    if (const auto& gold = a_cost.gold)
    {
        line.gold  = Message::Gold{gold->amount, gold->taker, gold->item};
        story.gold = DeathStory::Gold{gold->amount, gold->taker, Message::ItemName(gold->amount, gold->item, text)};
    }
    story.goldKept = a_cost.goldKept;
    if (a_cost.souls > 0)
    {
        line.souls  = Message::Souls{a_cost.souls, a_cost.dragon, a_cost.dragonTookGold};
        story.souls = DeathStory::Souls{a_cost.souls, a_cost.dragon, a_cost.dragonTookGold};
    }
    if (const auto& stress = a_cost.stress)
    {
        line.stress  = Message::Stress{stress->before, stress->after};
        story.stress = std::llround(stress->after) > std::llround(stress->before);
    }
    story.streak = StreakFor(a_cost.deaths, a_cost.multiplier, story.lossOn ? settings.count : 0);

    toTell.line = Message::DeathMessage(line, text);
    return toTell;
}

constexpr std::string_view OutcomeName(Quiz::Outcome a_outcome)
{
    switch (a_outcome)
    {
        case Quiz::Outcome::kRight:
            return "right";
        case Quiz::Outcome::kWrong:
            return "wrong";
        default:
            return "the price accepted";
    }
}

// no question could be shown: the usual price, told with no verdict
void PayWithoutQuiz(RE::PlayerCharacter* a_player)
{
    const auto unpaid = std::move(*g_unpaid);
    g_unpaid.reset();
    g_toTell = Describe(Charge(a_player, unpaid.blow, 1), unpaid.blow.first);
}

// the price charged as the answer has it, and the death made ready to tell
void Resolve(RE::PlayerCharacter* a_player, Quiz::Outcome a_outcome)
{
    auto unpaid = std::move(*g_unpaid);
    g_unpaid.reset();

    DeathStory::QuizResult result{a_outcome};
    if (!unpaid.answer.empty() && Quiz::Reveals(a_outcome, Config::Reveal()))
    {
        result.answer = unpaid.answer;
    }
    if (a_outcome == Quiz::Outcome::kRight)
    {
        Spare(a_player, unpaid.blow, result);
    }
    const auto times = Quiz::Charges(a_outcome);
    logs::info("quiz {}: {}, the price charged {} times", unpaid.id, OutcomeName(a_outcome), times);
    g_toTell = Describe(Charge(a_player, unpaid.blow, times), unpaid.blow.first, std::move(result));
}

// the quiz question, a frame after the blow (after the patron choice, if that came first)
void AskQuiz(RE::PlayerCharacter* a_player)
{
    auto& unpaid     = *g_unpaid;
    unpaid.asked     = true;
    const auto& quiz = Language::Quiz();
    if (g_quizPlace.seed == 0)
    {
        g_quizPlace.seed = Roll() | 1u;
    }

    const auto patron = StoryPatron();
    const auto tier   = Config::StreakOn() ? (std::min)(unpaid.blow.deaths, DeathStory::kTiers) : 0u;
    const auto deck   = static_cast<std::size_t>(patron) + 1; // after the shared deck, in the patrons' order
    const auto card   = Quiz::Deal(quiz, g_quizPlace, deck, tier, g_asked, Roll());
    if (!card)
    {
        logs::warn("no questions to ask, so the price is paid");
        PayWithoutQuiz(a_player);
        return;
    }

    const auto& question = quiz.decks[card->deck][card->index];
    g_asked.insert(question.id);
    const std::string accept{Language::Text().Get(Key::kQuizAccept)};
    auto answers = Quiz::Answers(question, accept.size());
    // the right answer anywhere in the row; accepting is first, so a stray key press costs only the usual price
    std::ranges::shuffle(answers, std::mt19937{Roll()});
    std::vector<std::string> buttons{accept};
    buttons.insert(buttons.end(), answers.begin(), answers.end());

    unpaid.id          = question.id;
    unpaid.answer      = question.answer;
    unpaid.rightButton = static_cast<std::size_t>(std::ranges::find(buttons, question.answer) - buttons.begin());
    logs::info("quiz {} asked, {} answers", question.id, answers.size());

    const auto shown = Boxes::Ask(Teller().Ask(patron, question.text), buttons,
                                  [](std::size_t a_button)
                                  {
                                      auto* player = RE::PlayerCharacter::GetSingleton();
                                      if (!g_unpaid || !player)
                                      {
                                          return;
                                      }
                                      Resolve(player, Quiz::Judge(a_button, g_unpaid->rightButton));
                                  });
    if (!shown)
    {
        logs::warn("the question box could not be made, so the price is paid");
        PayWithoutQuiz(a_player);
    }
}

// from the second death on
bool QuizAsks(bool a_first)
{
    return QuizOn() && !a_first;
}

bool ShouldRagdoll(RE::PlayerCharacter* a_player)
{
    return Recovery::ShouldRagdoll(Config::ragdoll.GetValue(), a_player->AsActorState()->IsSwimming(),
                                   a_player->IsOnMount());
}

void BecomeEthereal(RE::PlayerCharacter* a_player, float a_seconds)
{
    if (!Config::ethereal.GetValue() || a_seconds <= 0.0f)
    {
        return;
    }
    auto* spell = Forms::Ethereal();
    Magic::Cast(a_player, spell, a_player);
    g_ethereal = Magic::SetRemaining(a_player, spell, a_seconds);
}

// the move back from a fall has landed, so it can look like the player went down there
void EtherealAfterMove(RE::PlayerCharacter* a_player)
{
    g_etherealAfterMove = false;
    BecomeEthereal(a_player, (std::max)(g_timeline.ProtectRemaining(), g_timeline.PacifyRemaining()));
}

void GetBackUp(RE::PlayerCharacter* a_player, const std::optional<Falls::Spot>& a_ground)
{
    g_etherealAfterMove = false;
    g_ethereal          = false;
    if (Config::EnemyHealthPercent() > 0.0f)
    {
        Enemies::RestoreEnemies(a_player, Config::EnemyHealthPercent());
    }

    // knocked over on the ledge they are put back on, the player fell off it again
    const auto ragdoll = !a_ground && ShouldRagdoll(a_player);
    // held as down so the message waits until the player is up again, or standing where they were moved to
    const auto down    = ragdoll || a_ground ? Recovery::kDownTimeout : 0.0f;
    const auto protect = Config::ProtectSeconds();
    const auto pacify  = Config::PacifySeconds();
    g_timeline.Start({down, protect, pacify});

    // the sweep reads who is fighting whom, so it goes before everything is told to stop
    Enemies::ForgetHits();
    Enemies::Sweep(a_player, pacify);
    Enemies::StopAllCombat(a_player);

    if (a_ground)
    {
        Falls::MoveBack(a_player, *a_ground);
        g_etherealAfterMove = true;
        return;
    }

    if (ragdoll)
    {
        Knockdown::Begin(a_player);
    }
    BecomeEthereal(a_player, (std::max)(protect, pacify));

    if (down <= 0.0f)
    {
        g_tellWhenFree = true;
    }
}

void Recover(std::uint64_t a_generation)
{
    auto* player = RE::PlayerCharacter::GetSingleton();
    if (a_generation != g_generation || !player)
    {
        return;
    }

    // a hit inside the window was absorbed by Death Defiance System, so it costs nothing but needs the health back;
    // so is one landing while our box holds the game, which only a mod that unpauses menus lets happen
    if (g_timeline.Protected() || Boxes::IsOpen() || g_unpaid)
    {
        logs::info("death absorbed while recovering");
        Health::Restore(player, RE::ActorValue::kHealth, Config::HealthPercent());
        // or a fall inside the window would carry the player down for free
        if (const auto ground = Falls::SolidGround())
        {
            Falls::MoveBack(player, *ground);
        }
        return;
    }

    // the first death this character has had; with its story turned off it passes untold, but still comes first
    const auto firstEver = !g_explained;
    const auto first     = firstEver && Config::firstDeath.GetValue();
    // marked at the blow, not once told, so neither a second blow before then nor lore that cannot tell it comes first
    g_explained = true;
    // asked in the frame of the blow, so the game stands still on it until the player answers
    AskPatronIfUnknown(first);

    // the story told for this death asks for every sleep, so the count starts over
    g_sleeps = 0;
    // with the streak off every death counts as the first
    const auto deaths     = Config::StreakOn() ? g_deaths.fetch_add(1) + 1 : 1;
    const auto multiplier = Streak::Multiplier(deaths, Config::StreakMax());
    logs::info("death prevented, streak {}", deaths);

    const auto ground   = Falls::SolidGround();
    const auto killerID = g_killer.exchange(0);
    auto* killer        = killerID ? RE::TESForm::LookupByID<RE::Actor>(killerID) : nullptr;
    logs::info("killed by {}", killer ? killer->GetName() : "no one");

    // who may take the gold, and whether a dragon killed the player as an enemy, are only known until combat stops
    Blow blow{deaths, multiplier, first, ground.has_value()};
    if (Config::GoldPercent() > 0.0f)
    {
        // with nobody to take it the gold stays, so whatever a death takes can be won back
        if (const auto taker = Enemies::GoldTaker(player))
        {
            blow.taker = taker->GetHandle();
        }
        else
        {
            logs::info("nobody to take the gold, so it stays");
        }
    }
    if (killer && Config::SoulsPerDeath() > 0 && Enemies::TakesDragonSoul(player, killer))
    {
        blow.dragon = killer->GetHandle();
    }

    if (QuizAsks(firstEver))
    {
        // the price waits on the quiz, asked next frame so it comes after the patron choice
        g_unpaid = Unpaid{blow};
    }
    else
    {
        g_toTell = Describe(Charge(player, blow, 1), first);
    }

    Health::Restore(player, RE::ActorValue::kHealth, Config::HealthPercent());
    if (Config::restoreStaminaMagicka.GetValue())
    {
        Health::RestoreStaminaMagicka(player);
    }

    GetBackUp(player, ground);
}
} // namespace

void DeathOfSkills::Recovery::OnPreventedDeath(RE::FormID a_killer)
{
    g_killer = a_killer;
    std::uint64_t none{0};
    g_pending.compare_exchange_strong(none, g_generation.load() + 1);
}

void DeathOfSkills::Recovery::Tick(RE::PlayerCharacter* a_player, float a_delta)
{
    Boxes::Tick();

    // taken before the work, so a blow landing while it runs is caught too: inside the protection it is absorbed
    if (const auto pending = g_pending.exchange(0); pending != 0)
    {
        Recover(pending - 1);
    }

    // while one of our boxes holds the game nothing moves on; only a mod that unpauses menus lets this run then
    if (Boxes::IsOpen())
    {
        return;
    }
    if (g_unpaid && !g_unpaid->asked && !g_asking)
    {
        AskQuiz(a_player);
        if (Boxes::IsOpen())
        {
            return;
        }
    }
    if (g_tellWhenFree && g_toTell && !g_asking)
    {
        g_tellWhenFree = false;
        Tell();
    }
    if (!g_boxes.empty())
    {
        ShowNextBox();
        return;
    }

    // a dragon's death can come off the main thread, so its souls are handed back here, but not while the player is
    // down or a death is still to be told: a notice posted then is lost or lands in the middle
    if (!g_toTell && !g_unpaid && Knockdown::OnFeet(a_player))
    {
        if (const auto souls = Dragons::ReturnOwed(a_player); souls > 0)
        {
            Notify(Language::Text().Plural(Key::kNotifyDragonSoulsBack, souls));
        }
    }

    if (!g_timeline.Active())
    {
        return;
    }

    if (g_etherealAfterMove && Falls::Arrived())
    {
        EtherealAfterMove(a_player);
    }
    else if (g_ethereal && Falls::Arrived())
    {
        // attacking ends ethereal early, and then a fall hurts again
        g_ethereal = Magic::Has(a_player, Forms::Ethereal());
        // on landing, not in the air: a dive into deep water ends in a swim, which ends the fall
        if (const auto ground = (g_ethereal && Falls::Landed()) ? Falls::SolidGround() : std::nullopt)
        {
            logs::info("landed from a long fall while ethereal");
            Falls::MoveBack(a_player, *ground);
        }
    }

    if (g_timeline.PacifyRemaining() > 0.0f)
    {
        Enemies::Hold();
    }

    if (g_timeline.StandUpIfOnFeet(Knockdown::OnFeet(a_player) && Falls::Arrived()))
    {
        g_tellWhenFree = true;
    }

    const auto actions = g_timeline.Advance(a_delta);
    if (actions.standUp)
    {
        logs::info("still down when the wait ran out");
        g_tellWhenFree = true;
    }
    if (actions.sweep)
    {
        Enemies::Sweep(a_player, g_timeline.PacifyRemaining());
    }
    if (actions.finished)
    {
        logs::info("recovery over");
        g_etherealAfterMove = false;
        g_ethereal          = false;
    }
}

void DeathOfSkills::Recovery::OnGameLoaded()
{
    ++g_generation;
    g_pending           = 0;
    g_killer            = 0;
    g_etherealAfterMove = false;
    g_ethereal          = false;
    g_timeline.Stop();
    g_toTell.reset();
    g_unpaid.reset();
    g_tellWhenFree = false;
    g_asking       = false;
    g_boxes.clear();
    g_inGame = true;
    Boxes::OnGameLoaded();
    Falls::Forget();
}

bool DeathOfSkills::Recovery::FirstDeathExplained()
{
    return g_explained;
}

void DeathOfSkills::Recovery::SetFirstDeathExplained(bool a_explained)
{
    g_explained = a_explained;
}

std::int32_t DeathOfSkills::Recovery::Patron()
{
    return g_patron.load();
}

void DeathOfSkills::Recovery::SetPatron(std::int32_t a_patron)
{
    g_patron = DeathStory::FromIndex(a_patron) ? a_patron : -1;
}

bool DeathOfSkills::Recovery::InGame()
{
    return g_inGame.load();
}

std::uint32_t DeathOfSkills::Recovery::StreakDeaths()
{
    return g_deaths;
}

void DeathOfSkills::Recovery::SetStreakDeaths(std::uint32_t a_deaths)
{
    g_deaths = a_deaths;
}

std::uint32_t DeathOfSkills::Recovery::StreakSleeps()
{
    return g_sleeps;
}

void DeathOfSkills::Recovery::SetStreakSleeps(std::uint32_t a_sleeps)
{
    g_sleeps = a_sleeps;
}

void DeathOfSkills::Recovery::OnFullSleep()
{
    if (g_deaths == 0)
    {
        return;
    }

    const auto sleeps = g_sleeps.fetch_add(1) + 1;
    const auto needed = static_cast<std::uint32_t>(Config::SleepsNeeded());
    if (sleeps < needed)
    {
        logs::info("sleep {} of {} toward ending the streak", sleeps, needed);
        return;
    }
    ResetStreak("sleep");
}

void DeathOfSkills::Recovery::ResetStreak(std::string_view a_reason)
{
    g_sleeps = 0;
    if (g_deaths.exchange(0) == 0)
    {
        return;
    }

    logs::info("streak reset by {}", a_reason);
    if (Config::StreakOn())
    {
        Notify(std::string{Language::Text().Get(Key::kNotifyStreakOver)});
    }
}

const DeathOfSkills::Quiz::State& DeathOfSkills::Recovery::QuizState()
{
    return g_quizPlace;
}

void DeathOfSkills::Recovery::SetQuizState(const Quiz::State& a_state)
{
    g_quizPlace = a_state;
}
