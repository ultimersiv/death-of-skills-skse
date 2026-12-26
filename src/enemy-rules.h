#pragma once

#include <cstddef>
#include <optional>
#include <span>

namespace DeathOfSkills::EnemyRules
{
// what the sweep reads off an actor, so the decision can be made without the game
struct ActorFacts
{
    bool dead{false};
    bool playerSide{false}; // a follower, or something the player or a follower summoned
    bool hostileToPlayer{false};
    bool inCombat{false};
    bool targetsPlayerSide{false};
    bool targetsPlayer{false};
    bool summoned{false};
    bool essential{false};
    bool attackedByPlayer{false}; // hit by the player since the death
    bool dragon{false};
    bool humanoid{false};         // ActorTypeNPC: men, mer, vampires, dremora; not draugr, falmer or beasts
    bool boss{false};             // marked as the boss of a dungeon or lair
    float distanceSq{0.0f};
};

struct Settings
{
    float radius;
    bool calmFollowers;
    bool playerFighting{false}; // the player has hit someone since the death
};

bool InRange(const ActorFacts& a_facts, float a_radius);

// fighting the player or a follower, or would be the moment it noticed them
bool IsEnemy(const ActorFacts& a_facts, float a_radius);

// dragons and bosses keep their wounds unless a_healBosses, so a hard fight can be won over several deaths
bool KeepsWounds(const ActorFacts& a_facts, bool a_healBosses);

// whoever the player has hit is left to fight back, and once the player fights, so may their followers
bool ShouldCalm(const ActorFacts& a_facts, const Settings& a_settings);

// a calm already cast that has to come off: the player hit them, or the player is fighting and they are on their side
bool ShouldLiftCalm(const ActorFacts& a_facts, const Settings& a_settings);

// summons vanish and essential actors cannot be killed, so what they take could never be won back
bool CanWinBack(const ActorFacts& a_facts);

// a live dragon fighting the player, which can be killed for the soul back; a guard's stray fire is no enemy's
bool TakesDragonSoul(const ActorFacts& a_facts);

// close enough to the player's body to have taken the gold off it, about 15 metres
inline constexpr float kGoldReach{1024.0f};

// the nearest live actor fighting the player within kGoldReach that could be killed for the gold back; only people
// carry gold, unless a_creaturesTake
std::optional<std::size_t> PickGoldTaker(std::span<const ActorFacts> a_actors, bool a_creaturesTake);

// an arrow or spell already in the air when the player died is not the player choosing to fight
inline constexpr float kHitGraceSeconds{1.0f};

struct Hit
{
    bool targetIsActor{false};
    bool targetOnPlayerSide{false};
    bool weapon{false};     // a weapon, fists included
    bool projectile{false}; // arrows, bolts and aimed spells
    float secondsSinceDeath{0.0f};
};

// a cloak spell ticking on whoever stands close is not the player attacking, so only weapons and projectiles count
bool CountsAsAttack(const Hit& a_hit);
} // namespace DeathOfSkills::EnemyRules
