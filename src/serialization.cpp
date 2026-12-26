#include "serialization.h"

#include "pch.h"

#include "dragons.h"
#include "recovery.h"

namespace
{
namespace DragonSouls = DeathOfSkills::DragonSouls;

constexpr std::uint32_t kUniqueID{'DOSK'};
constexpr std::uint32_t kStreakRecord{'STRK'};
constexpr std::uint32_t kStreakVersion{1};
constexpr std::uint32_t kSleepsRecord{'SLEP'};
constexpr std::uint32_t kSleepsVersion{1};
constexpr std::uint32_t kExplainedRecord{'FRST'};
constexpr std::uint32_t kExplainedVersion{1};
constexpr std::uint32_t kDragonRecord{'DRGN'};
constexpr std::uint32_t kDragonVersion{1};
constexpr std::uint32_t kPatronRecord{'PTRN'};
constexpr std::uint32_t kPatronVersion{1};
constexpr std::uint32_t kQuizRecord{'QUIZ'};
constexpr std::uint32_t kQuizVersion{1};

void SaveDragons(SKSE::SerializationInterface* a_intfc)
{
    const auto data   = DragonSouls::Encode(DeathOfSkills::Dragons::Contents());
    const auto length = static_cast<std::uint32_t>(data.size() * sizeof(std::uint32_t));
    if (!a_intfc->WriteRecord(kDragonRecord, kDragonVersion, data.data(), length))
    {
        logs::error("could not save which dragons hold dragon souls");
    }
}

void LoadDragons(SKSE::SerializationInterface* a_intfc, std::uint32_t a_version, std::uint32_t a_length)
{
    // checked before the buffer is sized from it, so a damaged length cannot ask for gigabytes
    if (a_version != kDragonVersion || a_length % sizeof(std::uint32_t) != 0 ||
        a_length > DragonSouls::kMaxWords * sizeof(std::uint32_t))
    {
        logs::warn("dragon souls record version {} not understood; souls held by dragons are lost", a_version);
        return;
    }

    std::vector<std::uint32_t> data(a_length / sizeof(std::uint32_t));
    if (a_intfc->ReadRecordData(data.data(), a_length) != a_length)
    {
        logs::error("could not read which dragons hold dragon souls");
        return;
    }
    auto saved = DragonSouls::Decode(data);
    if (!saved)
    {
        logs::warn("dragon souls record not understood; souls held by dragons are lost");
        return;
    }

    // a dragon from a plugin no longer loaded can never die, so its souls are gone
    std::erase_if(saved->held,
                  [&](DragonSouls::Held& a_held)
                  {
                      if (a_intfc->ResolveFormID(a_held.dragon, a_held.dragon))
                      {
                          return false;
                      }
                      logs::warn("dragon {:08X} is gone with its plugin; {} dragon souls lost", a_held.dragon,
                                 a_held.souls);
                      return true;
                  });
    DeathOfSkills::Dragons::Restore(std::move(*saved));
}

void Save(SKSE::SerializationInterface* a_intfc)
{
    const std::uint32_t deaths{DeathOfSkills::Recovery::StreakDeaths()};
    if (!a_intfc->WriteRecord(kStreakRecord, kStreakVersion, deaths))
    {
        logs::error("could not save the death streak");
    }

    const std::uint32_t sleeps{DeathOfSkills::Recovery::StreakSleeps()};
    if (!a_intfc->WriteRecord(kSleepsRecord, kSleepsVersion, sleeps))
    {
        logs::error("could not save the sleeps toward ending the death streak");
    }

    const std::uint8_t explained{DeathOfSkills::Recovery::FirstDeathExplained()};
    if (!a_intfc->WriteRecord(kExplainedRecord, kExplainedVersion, explained))
    {
        logs::error("could not save that the first death was explained");
    }

    SaveDragons(a_intfc);

    const std::int8_t patron{static_cast<std::int8_t>(DeathOfSkills::Recovery::Patron())};
    if (!a_intfc->WriteRecord(kPatronRecord, kPatronVersion, patron))
    {
        logs::error("could not save who brought this character back");
    }

    const auto quiz   = DeathOfSkills::Quiz::Encode(DeathOfSkills::Recovery::QuizState());
    const auto length = static_cast<std::uint32_t>(quiz.size() * sizeof(std::uint32_t));
    if (!a_intfc->WriteRecord(kQuizRecord, kQuizVersion, quiz.data(), length))
    {
        logs::error("could not save the quiz's place in its questions");
    }
}

void LoadStreak(SKSE::SerializationInterface* a_intfc, std::uint32_t a_version, std::uint32_t a_length)
{
    std::uint32_t deaths{};
    if (a_version != kStreakVersion || a_length != sizeof(deaths))
    {
        logs::warn("death streak record version {} not understood; starting from zero", a_version);
        return;
    }

    if (a_intfc->ReadRecordData(deaths) != sizeof(deaths))
    {
        logs::error("could not read the death streak");
        return;
    }
    DeathOfSkills::Recovery::SetStreakDeaths(deaths);
}

void LoadSleeps(SKSE::SerializationInterface* a_intfc, std::uint32_t a_version, std::uint32_t a_length)
{
    std::uint32_t sleeps{};
    if (a_version != kSleepsVersion || a_length != sizeof(sleeps))
    {
        logs::warn("streak sleeps record version {} not understood; counting sleeps from zero", a_version);
        return;
    }

    if (a_intfc->ReadRecordData(sleeps) != sizeof(sleeps))
    {
        logs::error("could not read the sleeps toward ending the death streak");
        return;
    }
    DeathOfSkills::Recovery::SetStreakSleeps(sleeps);
}

void LoadExplained(SKSE::SerializationInterface* a_intfc, std::uint32_t a_version, std::uint32_t a_length)
{
    std::uint8_t explained{};
    if (a_version != kExplainedVersion || a_length != sizeof(explained))
    {
        logs::warn("first death record version {} not understood; it will be explained again", a_version);
        return;
    }

    if (a_intfc->ReadRecordData(explained) != sizeof(explained))
    {
        logs::error("could not read whether the first death was explained");
        return;
    }
    DeathOfSkills::Recovery::SetFirstDeathExplained(explained != 0);
}

void LoadPatron(SKSE::SerializationInterface* a_intfc, std::uint32_t a_version, std::uint32_t a_length)
{
    std::int8_t patron{};
    if (a_version != kPatronVersion || a_length != sizeof(patron))
    {
        logs::warn("patron record version {} not understood; the next death asks again", a_version);
        return;
    }

    if (a_intfc->ReadRecordData(patron) != sizeof(patron))
    {
        logs::error("could not read who brought this character back");
        return;
    }
    DeathOfSkills::Recovery::SetPatron(patron);
}

void LoadQuiz(SKSE::SerializationInterface* a_intfc, std::uint32_t a_version, std::uint32_t a_length)
{
    if (a_version != kQuizVersion || a_length != DeathOfSkills::Quiz::kStateWords * sizeof(std::uint32_t))
    {
        logs::warn("quiz record version {} not understood; the questions are shuffled anew", a_version);
        return;
    }

    std::vector<std::uint32_t> data(a_length / sizeof(std::uint32_t));
    if (a_intfc->ReadRecordData(data.data(), a_length) != a_length)
    {
        logs::error("could not read the quiz's place in its questions");
        return;
    }
    if (const auto state = DeathOfSkills::Quiz::Decode(data))
    {
        DeathOfSkills::Recovery::SetQuizState(*state);
    }
    else
    {
        logs::warn("quiz record not understood; the questions are shuffled anew");
    }
}

void Load(SKSE::SerializationInterface* a_intfc)
{
    std::uint32_t type{};
    std::uint32_t version{};
    std::uint32_t length{};
    while (a_intfc->GetNextRecordInfo(type, version, length))
    {
        if (type == kStreakRecord)
        {
            LoadStreak(a_intfc, version, length);
        }
        else if (type == kSleepsRecord)
        {
            LoadSleeps(a_intfc, version, length);
        }
        else if (type == kExplainedRecord)
        {
            LoadExplained(a_intfc, version, length);
        }
        else if (type == kDragonRecord)
        {
            LoadDragons(a_intfc, version, length);
        }
        else if (type == kPatronRecord)
        {
            LoadPatron(a_intfc, version, length);
        }
        else if (type == kQuizRecord)
        {
            LoadQuiz(a_intfc, version, length);
        }
    }
}

// a save without our records, or a new game, starts clean
void Revert(SKSE::SerializationInterface*)
{
    DeathOfSkills::Recovery::SetStreakDeaths(0);
    DeathOfSkills::Recovery::SetStreakSleeps(0);
    DeathOfSkills::Recovery::SetFirstDeathExplained(false);
    DeathOfSkills::Dragons::Restore({});
    DeathOfSkills::Recovery::SetPatron(-1);
    DeathOfSkills::Recovery::SetQuizState({});
}
} // namespace

void DeathOfSkills::Serialization::Register()
{
    auto* serialization = SKSE::GetSerializationInterface();
    if (!serialization)
    {
        logs::error(
            "no serialization interface; the death streak and the souls dragons hold will not survive a reload");
        return;
    }

    serialization->SetUniqueID(kUniqueID);
    serialization->SetSaveCallback(Save);
    serialization->SetLoadCallback(Load);
    serialization->SetRevertCallback(Revert);
}
