#include "enemies.h"

#include "pch.h"

#include "config.h"
#include "enemy-rules.h"
#include "essential.h"
#include "forms.h"
#include "health.h"
#include "magic.h"

namespace
{
namespace Config = DeathOfSkills::Config;
namespace Forms  = DeathOfSkills::Forms;
namespace Magic  = DeathOfSkills::Magic;
namespace Rules  = DeathOfSkills::EnemyRules;

// the calm's magnitude is the highest level it works on, so this reaches anyone
constexpr float kCalmMagnitude{1000.0f};

// actors the player has hit since the death; hits may be reported off the main thread
std::mutex g_attackedLock;
std::vector<RE::FormID> g_attacked;
std::atomic<std::chrono::steady_clock::rep> g_deathTime{0};

bool WasAttacked(RE::FormID a_id)
{
    const std::scoped_lock lock{g_attackedLock};
    return std::ranges::find(g_attacked, a_id) != g_attacked.end();
}

bool PlayerFighting()
{
    const std::scoped_lock lock{g_attackedLock};
    return !g_attacked.empty();
}

// the editor marks dungeon and lair bosses with it; a location is cleared once they die
bool IsBoss(RE::Actor* a_actor)
{
    const auto* boss  = Forms::BossRefType();
    const auto* extra = a_actor->extraList.GetByType<RE::ExtraLocationRefType>();
    return boss && extra && extra->locRefType == boss;
}

bool IsPlayerSide(RE::Actor* a_actor, RE::PlayerCharacter* a_player)
{
    if (a_actor == a_player || a_actor->IsPlayerTeammate())
    {
        return true;
    }

    if (!a_actor->IsCommandedActor())
    {
        return false;
    }

    const auto commander = a_actor->GetCommandingActor();
    return commander && (commander.get() == a_player || commander->IsPlayerTeammate());
}

Rules::ActorFacts ReadFacts(RE::Actor* a_actor, RE::PlayerCharacter* a_player)
{
    Rules::ActorFacts facts;
    facts.dead             = a_actor->IsDead();
    facts.playerSide       = IsPlayerSide(a_actor, a_player);
    facts.hostileToPlayer  = a_actor->IsHostileToActor(a_player);
    facts.inCombat         = a_actor->IsInCombat();
    facts.distanceSq       = a_actor->GetPosition().GetSquaredDistance(a_player->GetPosition());
    facts.attackedByPlayer = WasAttacked(a_actor->GetFormID());
    facts.summoned         = a_actor->IsCommandedActor();
    // gold or a soul given to an essential actor could never be won back
    facts.essential = a_actor->IsEssential() || DeathOfSkills::Essential::Flagged(a_actor);
    facts.dragon    = DeathOfSkills::Enemies::IsDragon(a_actor);
    facts.humanoid  = a_actor->IsHumanoid();
    facts.boss      = IsBoss(a_actor);

    const auto target       = a_actor->GetActorRuntimeData().currentCombatTarget.get();
    facts.targetsPlayer     = target.get() == a_player;
    facts.targetsPlayerSide = target && IsPlayerSide(target.get(), a_player);
    return facts;
}

// the actors the last sweep held; main thread only
std::vector<RE::ActorHandle> g_held;

// copied out first, since stopping combat can move actors between process lists
std::vector<RE::NiPointer<RE::Actor>> HighActors()
{
    std::vector<RE::NiPointer<RE::Actor>> actors;
    auto* lists = RE::ProcessLists::GetSingleton();
    if (!lists)
    {
        return actors;
    }

    for (auto& handle : lists->highActorHandles)
    {
        if (auto actor = handle.get(); actor && !actor->IsDisabled())
        {
            actors.push_back(std::move(actor));
        }
    }
    return actors;
}

void Calm(RE::Actor* a_actor, float a_remaining)
{
    auto* spell = Forms::Calm();
    if (!spell || Magic::SetRemaining(a_actor, spell, a_remaining))
    {
        return;
    }

    // cast by the actor on itself, so nobody is blamed and nothing has to fly
    Magic::Cast(a_actor, spell, a_actor, kCalmMagnitude, true);
    Magic::SetRemaining(a_actor, spell, a_remaining);
}
} // namespace

void DeathOfSkills::Enemies::ForgetHits()
{
    const std::scoped_lock lock{g_attackedLock};
    g_attacked.clear();
    g_deathTime = std::chrono::steady_clock::now().time_since_epoch().count();
}

void DeathOfSkills::Enemies::OnPlayerHit(RE::TESObjectREFR* a_target, RE::FormID a_source, RE::FormID a_projectile)
{
    auto* player       = RE::PlayerCharacter::GetSingleton();
    auto* actor        = a_target ? a_target->As<RE::Actor>() : nullptr;
    const auto* source = RE::TESForm::LookupByID(a_source);
    const auto since =
        std::chrono::steady_clock::now().time_since_epoch() - std::chrono::steady_clock::duration{g_deathTime.load()};

    Rules::Hit hit;
    hit.targetIsActor      = actor != nullptr;
    hit.targetOnPlayerSide = actor && player && IsPlayerSide(actor, player);
    hit.weapon             = source && source->Is(RE::FormType::Weapon);
    hit.projectile         = a_projectile != 0;
    hit.secondsSinceDeath  = std::chrono::duration<float>(since).count();
    if (!Rules::CountsAsAttack(hit))
    {
        return;
    }

    const std::scoped_lock lock{g_attackedLock};
    if (std::ranges::find(g_attacked, actor->GetFormID()) == g_attacked.end())
    {
        g_attacked.push_back(actor->GetFormID());
    }
}

void DeathOfSkills::Enemies::StopAllCombat(RE::PlayerCharacter* a_player)
{
    auto* lists = RE::ProcessLists::GetSingleton();
    if (a_player && lists)
    {
        // true keeps the alarm, so a crime is still a crime once the calm wears off
        lists->StopCombatAndAlarmOnActor(a_player, true);
    }
}

void DeathOfSkills::Enemies::Sweep(RE::PlayerCharacter* a_player, float a_remaining)
{
    if (!a_player || a_remaining <= 0.0f)
    {
        return;
    }

    const Rules::Settings settings{Config::Radius(), Config::calmFollowers.GetValue(), PlayerFighting()};
    g_held.clear();
    for (const auto& actor : HighActors())
    {
        const auto facts = ReadFacts(actor.get(), a_player);
        if (!Rules::ShouldCalm(facts, settings))
        {
            if (Rules::ShouldLiftCalm(facts, settings))
            {
                Magic::Dispel(actor.get(), Forms::Calm());
            }
            continue;
        }

        // undead, daedra, dragons, automatons and summons shrug the calm off, so stopping is what holds them
        if (facts.inCombat)
        {
            actor->StopCombat();
        }
        Calm(actor.get(), a_remaining);
        g_held.push_back(actor->GetHandle());
    }
}

void DeathOfSkills::Enemies::Hold()
{
    auto* const player  = RE::PlayerCharacter::GetSingleton();
    const auto fighting = PlayerFighting();
    for (const auto& handle : g_held)
    {
        // the player is fighting them, so the next sweep lets go (ShouldLiftCalm); let go now
        const auto actor = handle.get();
        if (actor && actor->IsInCombat() && !WasAttacked(actor->GetFormID()) &&
            !(fighting && IsPlayerSide(actor.get(), player)))
        {
            actor->StopCombat();
        }
    }
}

void DeathOfSkills::Enemies::RestoreEnemies(RE::PlayerCharacter* a_player, float a_healthPercent)
{
    if (!a_player)
    {
        return;
    }

    const auto radius     = Config::Radius();
    const auto healBosses = Config::restoreBossHealth.GetValue();
    for (const auto& actor : HighActors())
    {
        const auto facts = ReadFacts(actor.get(), a_player);
        if (!Rules::IsEnemy(facts, radius))
        {
            continue;
        }
        if (Rules::KeepsWounds(facts, healBosses))
        {
            logs::info("{} is a {}, so it keeps its wounds", actor->GetName(), facts.dragon ? "dragon" : "boss");
            continue;
        }

        Health::Restore(actor.get(), RE::ActorValue::kHealth, a_healthPercent);
        Health::RestoreStaminaMagicka(actor.get());
    }
}

bool DeathOfSkills::Enemies::IsDragon(const RE::Actor* a_actor)
{
    // not Actor::IsDragon(): it reads the dragon default object, which Skyrim.esm leaves empty
    const auto* dragon = Forms::DragonKeyword();
    const auto* base   = a_actor->GetActorBase();
    const auto* race   = a_actor->GetRace();
    return dragon && ((race && race->HasKeyword(dragon)) || (base && base->HasKeyword(dragon)));
}

bool DeathOfSkills::Enemies::TakesDragonSoul(RE::PlayerCharacter* a_player, RE::Actor* a_killer)
{
    if (!a_player || !a_killer)
    {
        return false;
    }
    return Rules::TakesDragonSoul(ReadFacts(a_killer, a_player));
}

RE::NiPointer<RE::Actor> DeathOfSkills::Enemies::GoldTaker(RE::PlayerCharacter* a_player)
{
    if (!a_player)
    {
        return {};
    }

    const auto actors = HighActors();
    std::vector<Rules::ActorFacts> facts;
    facts.reserve(actors.size());
    for (const auto& actor : actors)
    {
        facts.push_back(ReadFacts(actor.get(), a_player));
    }

    const auto nearest = Rules::PickGoldTaker(facts, Config::creaturesTakeGold.GetValue());
    return nearest ? actors[*nearest] : RE::NiPointer<RE::Actor>{};
}
