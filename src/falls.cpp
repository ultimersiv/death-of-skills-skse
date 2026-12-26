#include "falls.h"

#include "pch.h"

#include "config.h"

namespace
{
namespace Falls = DeathOfSkills::Falls;

// the game's own default
constexpr float kDefaultMinDrop{600.0f};

// main thread only
Falls::Tracker g_tracker;
RE::Setting* g_minDrop{nullptr};

// read by GetDeathState, which can run off the main thread
std::atomic<bool> g_letDie{false};

Falls::Mode Outcome()
{
    return Falls::Resolve(DeathOfSkills::Config::FallMode(), g_tracker.LongFall(), g_tracker.SolidGround().has_value());
}

Falls::Sample Read(RE::PlayerCharacter* a_player, RE::TESObjectCELL* a_cell)
{
    using State = RE::hkpCharacterStateTypes::hkpCharacterStateType;

    Falls::Sample sample;
    const auto position = a_player->GetPosition();
    sample.here         = {position.x, position.y, position.z, a_player->GetAngleZ()};
    const auto* world   = a_player->GetWorldspace();
    sample.area         = a_cell->IsInteriorCell() || !world ? a_cell->GetFormID() : world->GetFormID();

    const auto* controller = a_player->GetCharController();
    const auto* actorState = a_player->AsActorState();
    const auto state       = controller ? controller->context.currentState : State::kOnGround;
    sample.exempt = !controller || a_player->IsOnMount() || actorState->IsSwimming() || actorState->IsFlying() ||
                    state == State::kSwimming || state == State::kFlying;
    // thrown or lying still, a ragdoll reads as in the air, so its height says nothing about a fall
    const auto ragdoll = a_player->IsInRagdollState();
    sample.onGround    = !sample.exempt && !ragdoll && state == State::kOnGround;
    sample.inAir       = !sample.exempt && !ragdoll && (state == State::kJumping || state == State::kInAir);
    return sample;
}

// the call behind Papyrus MoveTo, which CommonLib keeps private
void MoveTo(RE::PlayerCharacter* a_player, const RE::NiPoint3& a_position, const RE::NiPoint3& a_rotation)
{
    using func_t = void(RE::TESObjectREFR*, const RE::ObjectRefHandle&, RE::TESObjectCELL*, RE::TESWorldSpace*,
                        const RE::NiPoint3&, const RE::NiPoint3&);
    static REL::Relocation<func_t> func{RELOCATION_ID(56227, 56626)};
    // ground is only kept within the player's current cell or worldspace, so those are the target
    func(a_player, a_player->CreateRefHandle(), a_player->GetParentCell(), a_player->GetWorldspace(), a_position,
         a_rotation);
}
} // namespace

void DeathOfSkills::Falls::Load()
{
    if (auto* settings = RE::GameSettingCollection::GetSingleton())
    {
        g_minDrop = settings->GetSetting("fJumpFallHeightMin");
    }
    if (!g_minDrop)
    {
        logs::warn("fJumpFallHeightMin not found; falls count from {} units", kDefaultMinDrop);
    }
}

void DeathOfSkills::Falls::Update(RE::PlayerCharacter* a_player, float a_delta)
{
    // between cells while loading
    auto* cell = a_player->GetParentCell();
    if (!cell)
    {
        return;
    }

    const auto minDrop = g_minDrop ? g_minDrop->GetFloat() : kDefaultMinDrop;
    const auto wasLong = g_tracker.LongFall();
    g_tracker.Update(Read(a_player, cell), a_delta, minDrop);
    if (g_tracker.LongFall() && !wasLong)
    {
        // the game's own measure, to compare in the log: mods such as paragliders reset it
        const auto* controller = a_player->GetCharController();
        logs::info("falling far enough to get hurt; the game counts {:.0f} units",
                   controller ? controller->fallStartHeight - a_player->GetPositionZ() : 0.0f);
    }
    g_letDie = Outcome() == Mode::kRealDeath;
}

bool DeathOfSkills::Falls::LetDie()
{
    return g_letDie;
}

std::optional<DeathOfSkills::Falls::Spot> DeathOfSkills::Falls::SolidGround()
{
    return Outcome() == Mode::kSolidGround ? g_tracker.SolidGround() : std::nullopt;
}

bool DeathOfSkills::Falls::Landed()
{
    return g_tracker.Landed();
}

void DeathOfSkills::Falls::MoveBack(RE::PlayerCharacter* a_player, const Spot& a_spot)
{
    logs::info("back on solid ground, {:.0f} units up", a_spot.z - a_player->GetPositionZ());
    MoveTo(a_player, {a_spot.x, a_spot.y, a_spot.z}, {0.0f, 0.0f, a_spot.heading});
    g_tracker.PutBack(a_spot);
    g_letDie = false;
}

bool DeathOfSkills::Falls::Arrived()
{
    return !g_tracker.PuttingBack();
}

void DeathOfSkills::Falls::Forget()
{
    g_tracker.Reset();
    g_letDie = false;
}
