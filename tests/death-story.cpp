#include "death-story.h"

#include <doctest/doctest.h>
#include <fstream>
#include <iterator>

namespace
{
using namespace DeathOfSkills::DeathStory;
namespace Lore = DeathOfSkills::Lore;
namespace Quiz = DeathOfSkills::Quiz;

constexpr auto kLore{R"([Patron Question]
Who?
[Akatosh 1]
Tier one, {deaths}.
[Akatosh 2]
Tier two.
[Akatosh 5]
Tier five, {deaths}.
[Akatosh Fall]
Fell.
[Akatosh Skills]
Lead:
[Skill One-Handed]
the sword
[Skill Block]
the shield
[Skill Sneak]
the shadows
[Skill Archery]
the bow
[Skills Lost]
{list} loses {amount}.|{list} each lose {amount}.
[Levels Lost]
{list} falls to {levels}.|{list} fall to {levels}.
{list} falls a level.|{list} each fall a level.
[Nothing Lost]
Nothing lost.
[Gold Taken]
{taker} took {amount} {item}.
[Gold Kept]
Gold kept.
[Gold And Souls]
{taker} took {amount} {item} and a soul.|{taker} took {amount} {item} and {n} souls.
[Souls]
{dragon} took a soul.|{dragon} took {n} souls.
[Stress]
Shaking.
[Akatosh Closing]
{rest}, or {next} pay.
[Akatosh Closing Max]
At most, until you {rest}.
[Akatosh Closing Endless]
Endless.
[Akatosh Closing Off]
Off.
[Akatosh First]
First.
[Akatosh First Fall]
Falls go back.
[Akatosh First Streak]
Until you {rest}.
[Akatosh First Streak Endless]
Forever.
[First Skills]
{who} lose {amount}{levelrule}.
[First Gold]
Enemies take {percent}%.
[First Calm]
Calm.
)"};

const Lore::File& TestLore()
{
    static const auto file = Lore::Parse(kLore);
    return file;
}

// always the first line still in the running
Teller MakeTeller(const Lore::File& a_lore = TestLore())
{
    return Teller{a_lore, DeathOfSkills::Translation::Defaults(), [](std::size_t) { return std::size_t{0}; }};
}

Death Base()
{
    Death death;
    death.patron            = Patron::kAkatosh;
    death.deaths            = 1;
    death.lossPercent       = 50;
    death.streak.sleepHours = 6.0f;
    death.streak.nextSkills = 6;
    return death;
}

Skill Hit(std::string a_name, std::size_t a_index, float a_percent = 50.0f)
{
    return {std::move(a_name), a_index, a_percent, false, 0};
}

Skill LevelLost(std::string a_name, std::size_t a_index, std::int32_t a_level)
{
    return {std::move(a_name), a_index, 0.0f, true, a_level};
}

std::string ReadFile(const char* a_path)
{
    std::ifstream file{a_path, std::ios::binary};
    return {std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
}

// a picker for trying every combination of the lines a story can take: one wheel per pick, the last turning fastest;
// the wheels after a turned one start again from their first line
class Odometer
{
  public:
    std::size_t Pick(std::size_t a_count)
    {
        if (m_next == m_wheels.size())
        {
            m_wheels.push_back({0, a_count});
        }
        return m_wheels[m_next++].chosen;
    }

    // false once every combination was tried
    bool Advance()
    {
        // a story that picked fewer lines than the last one leaves no wheels behind
        m_wheels.resize(m_next);
        m_next = 0;
        while (!m_wheels.empty() && m_wheels.back().chosen + 1 == m_wheels.back().count)
        {
            m_wheels.pop_back();
        }
        if (m_wheels.empty())
        {
            return false;
        }
        ++m_wheels.back().chosen;
        return true;
    }

  private:
    struct Wheel
    {
        std::size_t chosen;
        std::size_t count;
    };

    std::vector<Wheel> m_wheels;
    std::size_t m_next{0};
};
} // namespace

TEST_CASE("a death is told as the opening, the skills with their images, and how the streak ends")
{
    auto death   = Base();
    death.skills = {Hit("One-Handed", 0), Hit("Block", 3)};
    CHECK(MakeTeller().Regular(death) ==
          "Tier one, one. Lead: the sword and the shield. One-Handed and Block each lose "
          "half a bar. Sleep six hours or cure yourself of disease, or six skills pay.");
}

TEST_CASE("the opening follows the streak, and every death past the last tier uses it")
{
    auto death   = Base();
    death.deaths = 2;
    CHECK(MakeTeller().Regular(death).starts_with("Tier two."));
    death.deaths = 7;
    CHECK(MakeTeller().Regular(death).starts_with("Tier five, seven."));
    // no lines for the third tier, so there is no story to tell
    death.deaths = 3;
    CHECK(MakeTeller().Regular(death).empty());
}

TEST_CASE("a skill that had less in its bar than the share lost up to it")
{
    auto death   = Base();
    death.skills = {Hit("Sneak", 9), Hit("Block", 3, 30.0f)};
    CHECK(MakeTeller().Regular(death).find("Sneak and Block each lose up to half a bar.") != std::string::npos);
}

TEST_CASE("levels lost are named with the level they fall to, while three or fewer fell")
{
    auto death   = Base();
    death.skills = {LevelLost("Sneak", 9, 54), LevelLost("Archery", 2, 49)};
    CHECK(MakeTeller().Regular(death).find("Sneak and Archery fall to 54 and 49.") != std::string::npos);

    death.skills = {LevelLost("Sneak", 9, 54), LevelLost("Archery", 2, 49), LevelLost("Block", 3, 20),
                    LevelLost("Alchemy", 10, 15)};
    CHECK(MakeTeller().Regular(death).find("Sneak, Archery, Block and Alchemy each fall a level.") !=
          std::string::npos);
}

TEST_CASE("past nine skills the list is counted, with two named")
{
    auto death = Base();
    for (std::size_t i = 0; i < 10; ++i)
    {
        death.skills.push_back(Hit("Skill" + std::to_string(i), 17));
    }
    CHECK(MakeTeller().Regular(death).find("Ten skills, Skill0 and Skill1 among them, each lose half a bar.") !=
          std::string::npos);
}

TEST_CASE("with nothing lost the story says so, unless there is no skill loss at all")
{
    auto death = Base();
    CHECK(MakeTeller().Regular(death).find("Nothing lost.") != std::string::npos);
    death.lossOn = false;
    CHECK(MakeTeller().Regular(death).find("Nothing lost.") == std::string::npos);
}

TEST_CASE("the gold, the dragon souls, or both together")
{
    auto death = Base();
    death.gold = Gold{57, "Bandit Chief", "Septims"};
    CHECK(MakeTeller().Regular(death).find("Bandit Chief took 57 Septims.") != std::string::npos);

    death.souls = Souls{2, "Mirmulnir", false};
    auto text   = MakeTeller().Regular(death);
    CHECK(text.find("Bandit Chief took 57 Septims. Mirmulnir took two souls.") != std::string::npos);

    death.gold  = Gold{57, "Mirmulnir", "Septims"};
    death.souls = Souls{1, "Mirmulnir", true};
    text        = MakeTeller().Regular(death);
    CHECK(text.find("Mirmulnir took 57 Septims and a soul.") != std::string::npos);
    CHECK(text.find("took a soul.") == std::string::npos);

    death.gold.reset();
    death.souls.reset();
    death.goldKept = true;
    CHECK(MakeTeller().Regular(death).find("Gold kept.") != std::string::npos);
}

TEST_CASE("a fall and the stress have their own lines")
{
    auto death   = Base();
    death.fall   = true;
    death.stress = true;
    CHECK(
        MakeTeller().Regular(death) ==
        "Tier one, one. Fell. Nothing lost. Shaking. Sleep six hours or cure yourself of disease, or six skills pay.");
}

TEST_CASE("the closing tells how the streak ends, at its height, when nothing ends it, and when it is off")
{
    auto death              = Base();
    death.streak.sleepHours = std::nullopt;
    CHECK(MakeTeller().Regular(death).ends_with("Cure yourself of disease, or six skills pay."));

    death.streak.atMax = true;
    CHECK(MakeTeller().Regular(death).ends_with("At most, until you cure yourself of disease."));

    // at the cap with nothing to end the streak, every death costs the same from now on
    death.streak.cure = false;
    CHECK(MakeTeller().Regular(death).ends_with("Off."));

    death.streak.atMax = false;
    CHECK(MakeTeller().Regular(death).ends_with("Endless."));

    death.streak.on = false;
    CHECK(MakeTeller().Regular(death).ends_with("Off."));

    // a line asking for what the death cannot give is passed over
    death                   = Base();
    death.streak.nextSkills = 0;
    CHECK(MakeTeller().Regular(death) == "Tier one, one. Nothing lost.");

    death                   = Base();
    death.streak.sleepHours = 1.0f;
    death.streak.cure       = false;
    CHECK(MakeTeller().Regular(death).ends_with("Sleep one hour, or six skills pay."));

    death                     = Base();
    death.streak.sleepsNeeded = 3;
    CHECK(MakeTeller().Regular(death).ends_with(
        "Sleep six hours three times or cure yourself of disease, or six skills pay."));
}

TEST_CASE("the same line is not told twice in a row")
{
    Lore::File lore;
    lore.sections["Akatosh 1"] = {"First line.", "Second line."};
    auto teller                = MakeTeller(lore);
    auto death                 = Base();
    CHECK(teller.Regular(death) == "First line.");
    CHECK(teller.Regular(death) == "Second line.");
    CHECK(teller.Regular(death) == "First line.");
}

TEST_CASE("too long for a box, the images go first, then the stress, the names, the fall, the closing and the opening")
{
    const std::string opening(300, 'o');
    const std::string padding(200, 'p');
    Lore::File lore;
    lore.sections["Akatosh 1"]        = {opening};
    lore.sections["Akatosh Skills"]   = {"Lead:"};
    lore.sections["Skill One-Handed"] = {padding};
    lore.sections["Skills Lost"]      = {"{list} lose.|{list} lose."};
    lore.sections["Stress"]           = {std::string(150, 's')};

    auto death   = Base();
    death.stress = true;
    death.skills = {Hit("One-Handed", 0)};
    auto text    = MakeTeller(lore).Regular(death);
    CHECK(text.find(padding) == std::string::npos);
    CHECK(text.find("sss") != std::string::npos);

    lore.sections["Stress"] = {std::string(340, 's')};
    text                    = MakeTeller(lore).Regular(death);
    CHECK(text.find("sss") == std::string::npos);
    CHECK(text.ends_with("One-Handed lose."));

    // what was taken is told even when the opening cannot fit
    lore.sections["Akatosh 1"] = {std::string(800, 'o')};
    CHECK(MakeTeller(lore).Regular(death) == "One skill lose.");

    lore.sections["Skills Lost"] = {std::string(600, 'l')};
    CHECK(MakeTeller(lore).Regular(death).empty());
}

TEST_CASE("the first death weaves each rule after its cost, as the settings have them")
{
    auto death   = Base();
    death.skills = {Hit("One-Handed", 0)};
    death.gold   = Gold{23, "Bandit", "Septims"};

    Rules rules;
    rules.goldPercent = 5.0f;
    rules.fallBack    = true;
    const auto boxes  = MakeTeller().First(death, rules);
    REQUIRE(boxes.size() == 1);
    CHECK(boxes.front() ==
          "First. One-Handed loses half a bar. Your three greatest skills lose half a bar, and one with an empty bar "
          "falls a level. Bandit took 23 Septims. Enemies take 5%. Calm. Falls go back. Until "
          "you sleep six hours or cure yourself of disease.");

    // with the quiz on, the story ends by telling the trial to come
    auto lore                           = TestLore();
    lore.sections["Akatosh First Quiz"] = {"Questions next time."};
    rules.quiz                          = true;
    CHECK(MakeTeller(lore).First(death, rules).back().ends_with("cure yourself of disease. Questions next time."));
    rules.quiz = false;

    rules.skillCount   = 18;
    rules.skillsTicked = 18;
    rules.loseLevels   = false;
    rules.goldPercent.reset();
    rules.calm     = false;
    rules.fallBack = false;
    // every skill pays and no gold goes, so a streak has nothing to add
    CHECK(MakeTeller().First(death, rules).front() ==
          "First. One-Handed loses half a bar. Every skill you have lose half a bar. Bandit took 23 Septims.");
}

TEST_CASE("a first death past two boxes leaves out the stress, then the fall, never a rule")
{
    auto death   = Base();
    death.fall   = true;
    death.stress = true;
    Rules rules;
    rules.fallBack = true;
    // short enough: all of it, in one box
    REQUIRE(MakeTeller().First(death, rules).size() == 1);
    CHECK(MakeTeller().First(death, rules).front().find("Fell. ") != std::string::npos);
    CHECK(MakeTeller().First(death, rules).front().find("Shaking.") != std::string::npos);

    Lore::File lore                = TestLore();
    lore.sections["Akatosh First"] = {std::string(400, 'F')};
    lore.sections["Akatosh Fall"]  = {std::string(400, 'L')};
    lore.sections["First Calm"]    = {std::string(400, 'C')};
    const auto boxes               = MakeTeller(lore).First(death, rules);
    REQUIRE(boxes.size() == kFirstBoxes);
    for (const auto& box : boxes)
    {
        CHECK(box.find("LLL") == std::string::npos);
        CHECK(box.find("Shaking.") == std::string::npos);
    }
    CHECK(boxes.back().find("Falls go back.") != std::string::npos);
}

TEST_CASE("a first death too long for one box goes on in the next, between sentences")
{
    Lore::File lore                = TestLore();
    lore.sections["First Calm"]    = {std::string(400, 'C')};
    lore.sections["Akatosh First"] = {std::string(400, 'F')};

    auto death       = Base();
    const auto boxes = MakeTeller(lore).First(death, Rules{});
    REQUIRE(boxes.size() == 2);
    CHECK(boxes[0].starts_with("FFF"));
    CHECK(boxes[1].starts_with("CCC"));
    for (const auto& box : boxes)
    {
        CHECK(Lore::Characters(box) <= kBoxCharacters);
    }
}

TEST_CASE("each patron has a section name of its own, and a number from the ini picks it")
{
    CHECK(SectionName(Patron::kArkay) == "Arkay");
    CHECK(SectionName(Patron::kHermaeusMora) == "Hermaeus Mora");
    CHECK(SectionName(Patron::kSanguine) == "Sanguine");
    CHECK(FromIndex(0) == Patron::kAkatosh);
    CHECK(FromIndex(2) == Patron::kTsun);
    CHECK(FromIndex(3) == Patron::kHermaeusMora);
    CHECK(FromIndex(4) == Patron::kSanguine);
    CHECK_FALSE(FromIndex(-1));
    CHECK_FALSE(FromIndex(kPatronCount));
}

TEST_CASE("after the patron's question, the story tells the verdict, the answer, and what was spared or taken")
{
    auto lore                            = TestLore();
    lore.sections["Akatosh Quiz Right"]  = {"Right."};
    lore.sections["Akatosh Quiz Wrong"]  = {"Wrong."};
    lore.sections["Akatosh Quiz Reveal"] = {"It was {answer}."};
    lore.sections["Spared Skills"]       = {"{list} keeps all.|{list} keep all."};
    lore.sections["Spared Gold"]         = {"{taker} gets nothing."};
    lore.sections["Spared Souls"]        = {"{dragon} gets no soul."};

    auto death = Base();
    death.quiz = QuizResult{Quiz::Outcome::kRight, std::nullopt, {"One-Handed", "Block"}, "Bandit", "Mirmulnir"};
    CHECK(MakeTeller(lore).Regular(death) ==
          "Tier one, one. Right. One-Handed and Block keep all. Bandit gets nothing. Mirmulnir gets no soul. Sleep six "
          "hours or cure yourself of disease, or six skills pay.");

    death.quiz   = QuizResult{Quiz::Outcome::kWrong, "Akatosh"};
    death.skills = {Hit("Sneak", 9)};
    CHECK(MakeTeller(lore).Regular(death) ==
          "Tier one, one. Wrong. It was Akatosh. Lead: the shadows. Sneak loses half a bar. Sleep six hours or cure "
          "yourself of disease, or six skills pay.");
}

TEST_CASE("the question comes after the patron's challenge")
{
    auto lore                         = TestLore();
    lore.sections["Akatosh Quiz Ask"] = {"Answer me:"};

    auto teller = MakeTeller(lore);
    CHECK(teller.Ask(Patron::kAkatosh, "Who is the god of time?") == "Answer me: Who is the god of time?");
    // with no challenge written, the question stands alone
    CHECK(teller.Ask(Patron::kTsun, "Who guards the bridge?") == "Who guards the bridge?");
}

TEST_CASE("the rule of a section says what its lines may hold")
{
    REQUIRE(RuleFor("Akatosh 3"));
    CHECK(RuleFor("Akatosh 3")->placeholders == std::vector<std::string_view>{"deaths"});
    CHECK(RuleFor("Hermaeus Mora Closing"));
    CHECK(RuleFor("Skill Heavy Armor"));
    CHECK(RuleFor("Gold Taken"));
    CHECK_FALSE(RuleFor("Akatosh 6"));
    CHECK_FALSE(RuleFor("Skill Hand to Hand"));
    CHECK_FALSE(RuleFor("Sheogorath 1"));
    CHECK_FALSE(RuleFor("Akatoshh 1"));
}

TEST_CASE("the shipped English lore has every pool, keeps every line, and tells a heavy death within one box")
{
    auto lore = Lore::Parse(ReadFile("release/DeathOfSkills_Lore_ENGLISH.txt"));
    REQUIRE_FALSE(lore.sections.empty());
    for (const auto& dropped : Lore::Check(lore, RuleFor))
    {
        INFO(dropped.section, ": ", dropped.line);
        CHECK(dropped.reason.empty());
    }

    for (const auto* shared : {"Patron Question", "Skills Lost", "Levels Lost", "Nothing Lost", "Gold Taken",
                               "Gold Kept", "Gold And Souls", "Souls", "Stress", "First Skills", "First Gold",
                               "First Calm", "Spared Skills", "Spared Gold", "Spared Souls"})
    {
        INFO(shared);
        CHECK(lore.Find(shared));
    }
    for (const auto* skill : {"One-Handed", "Two-Handed", "Archery", "Block", "Smithing", "Heavy Armor", "Light Armor",
                              "Pickpocket", "Lockpicking", "Sneak", "Alchemy", "Speech", "Alteration", "Conjuration",
                              "Destruction", "Illusion", "Restoration", "Enchanting"})
    {
        INFO(skill);
        CHECK(lore.Find(std::string{"Skill "} + skill));
    }

    for (std::int32_t i = 0; i < kPatronCount; ++i)
    {
        const auto patron = std::string{SectionName(*FromIndex(i))};
        for (const auto* suffix : {"1",
                                   "2",
                                   "3",
                                   "4",
                                   "5",
                                   "Fall",
                                   "Skills",
                                   "Closing",
                                   "Closing Max",
                                   "Closing Endless",
                                   "Closing Off",
                                   "First",
                                   "First Fall",
                                   "First Streak",
                                   "First Streak Endless",
                                   "Quiz Ask",
                                   "Quiz Right",
                                   "Quiz Wrong",
                                   "Quiz Accepted",
                                   "Quiz Reveal",
                                   "First Quiz"})
        {
            INFO(patron, " ", std::string_view{suffix});
            CHECK(lore.Find(patron + " " + suffix));
        }
    }
    for (std::int32_t i = 0; i < kPatronCount; ++i)
    {
        for (std::uint32_t tier = 1; tier <= kTiers; ++tier)
        {
            const auto section = std::string{SectionName(*FromIndex(i))} + " " + std::to_string(tier);
            INFO(section);
            REQUIRE(lore.Find(section));
            CHECK(lore.Find(section)->size() >= 20);
        }
    }

    // fifteen skills at the fifth death, six of them a level down, a fall, gold, souls and stress
    auto death   = Base();
    death.deaths = 5;
    death.fall   = true;
    for (std::size_t i = 0; i < 15; ++i)
    {
        death.skills.push_back(i < 6 ? LevelLost("Restoration", i, 40) : Hit("Restoration", i));
    }
    death.gold   = Gold{1234, "Forsworn Briarheart", "Septims"};
    death.souls  = Souls{3, "Mirmulnir", false};
    death.stress = true;
    for (std::int32_t i = 0; i < kPatronCount; ++i)
    {
        death.patron = *FromIndex(i);
        Teller teller{lore, DeathOfSkills::Translation::Defaults(), [](std::size_t a_count) { return a_count - 1; }};
        for (int run = 0; run < 5; ++run)
        {
            const auto text = teller.Regular(death);
            INFO(SectionName(death.patron), ": ", text);
            CHECK_FALSE(text.empty());
            CHECK(Lore::Characters(text) <= kBoxCharacters);
        }
        // and with a wrong answer told on top
        death.quiz      = QuizResult{Quiz::Outcome::kWrong, "Potentate Versidue-Shaie"};
        const auto told = teller.Regular(death);
        INFO(SectionName(death.patron), ": ", told);
        CHECK_FALSE(told.empty());
        CHECK(Lore::Characters(told) <= kBoxCharacters);
        death.quiz.reset();
    }
}

TEST_CASE("every line combination of each patron's first death, every rule on, fits the first death's boxes")
{
    const auto lore = Lore::Parse(ReadFile("release/DeathOfSkills_Lore_ENGLISH.txt"));
    Rules rules;
    rules.goldPercent = 5.0f;
    rules.fallBack    = true;
    rules.quiz        = true;

    // Restoration, Destruction and Conjuration lose progress; a long name, five figures of gold, three sleeps
    auto longFills                = Base();
    longFills.gold                = Gold{12345, "Silver-Blood Mercenary", "Septims"};
    longFills.streak.sleepsNeeded = 3;
    longFills.skills              = {Hit("Restoration", 16), Hit("Destruction", 14), Hit("Conjuration", 13)};
    // Conjuration had an empty bar and loses a level, a line of its own
    auto levelLost   = Base();
    levelLost.gold   = Gold{1234, "Forsworn Briarheart", "Septims"};
    levelLost.skills = {Hit("Restoration", 16), Hit("Destruction", 14), LevelLost("Conjuration", 13, 40)};

    const std::pair<std::string_view, Death> deaths[]{{"long fills", longFills}, {"a level lost", levelLost}};
    for (const auto& scenario : deaths)
    {
        auto death = scenario.second;
        // the fall and the stress may make room; the costs and the rules never do
        death.fall   = true;
        death.stress = true;
        for (std::int32_t i = 0; i < kPatronCount; ++i)
        {
            death.patron = *FromIndex(i);
            Odometer odometer;
            std::size_t tries{0};
            std::size_t tooLong{0};
            std::string example;
            do
            {
                Teller teller{lore, DeathOfSkills::Translation::Defaults(),
                              [&odometer](std::size_t a_count) { return odometer.Pick(a_count); }};
                const auto boxes = teller.First(death, rules);
                ++tries;
                auto fits = !boxes.empty() && boxes.size() <= kFirstBoxes;
                for (const auto& box : boxes)
                {
                    fits = fits && Lore::Characters(box) <= kBoxCharacters;
                }
                if (!fits)
                {
                    if (tooLong == 0)
                    {
                        for (const auto& box : boxes)
                        {
                            example += "[" + box + "] ";
                        }
                    }
                    ++tooLong;
                }
            } while (odometer.Advance());
            INFO(scenario.first, ", ", SectionName(death.patron), ": ", tooLong, " of ", tries,
                 " did not fit, such as ", example);
            CHECK(tooLong == 0);
        }
    }
}
