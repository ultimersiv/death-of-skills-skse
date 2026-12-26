#include "enemy-rules.h"

bool DeathOfSkills::EnemyRules::InRange(const ActorFacts& a_facts, float a_radius)
{
    return a_radius > 0.0f && a_facts.distanceSq <= a_radius * a_radius;
}

bool DeathOfSkills::EnemyRules::IsEnemy(const ActorFacts& a_facts, float a_radius)
{
    if (a_facts.dead || a_facts.playerSide || !InRange(a_facts, a_radius))
    {
        return false;
    }

    // a provoked neutral is not hostile by faction but is still fighting the player
    return a_facts.hostileToPlayer || (a_facts.inCombat && a_facts.targetsPlayerSide);
}

bool DeathOfSkills::EnemyRules::KeepsWounds(const ActorFacts& a_facts, bool a_healBosses)
{
    return !a_healBosses && (a_facts.dragon || a_facts.boss);
}

bool DeathOfSkills::EnemyRules::ShouldCalm(const ActorFacts& a_facts, const Settings& a_settings)
{
    if (a_facts.playerSide)
    {
        // a follower still swinging would break the calm on everyone it hits
        return a_settings.calmFollowers && !a_settings.playerFighting && !a_facts.dead && a_facts.inCombat &&
               InRange(a_facts, a_settings.radius);
    }

    return !a_facts.attackedByPlayer && IsEnemy(a_facts, a_settings.radius);
}

bool DeathOfSkills::EnemyRules::ShouldLiftCalm(const ActorFacts& a_facts, const Settings& a_settings)
{
    if (a_facts.playerSide)
    {
        return a_settings.playerFighting || !a_settings.calmFollowers;
    }

    return a_facts.attackedByPlayer;
}

bool DeathOfSkills::EnemyRules::CanWinBack(const ActorFacts& a_facts)
{
    return !a_facts.playerSide && !a_facts.summoned && !a_facts.essential;
}

bool DeathOfSkills::EnemyRules::TakesDragonSoul(const ActorFacts& a_facts)
{
    return a_facts.dragon && !a_facts.dead && CanWinBack(a_facts) && (a_facts.hostileToPlayer || a_facts.targetsPlayer);
}

std::optional<std::size_t> DeathOfSkills::EnemyRules::PickGoldTaker(std::span<const ActorFacts> a_actors,
                                                                    bool a_creaturesTake)
{
    std::optional<std::size_t> nearest;
    for (std::size_t i = 0; i < a_actors.size(); ++i)
    {
        const auto& facts  = a_actors[i];
        const auto carries = a_creaturesTake || facts.humanoid;
        const auto inReach = facts.distanceSq <= kGoldReach * kGoldReach;
        if (facts.dead || !CanWinBack(facts) || !carries || !inReach || !facts.inCombat || !facts.targetsPlayer)
        {
            continue;
        }
        if (!nearest || facts.distanceSq < a_actors[*nearest].distanceSq)
        {
            nearest = i;
        }
    }
    return nearest;
}

bool DeathOfSkills::EnemyRules::CountsAsAttack(const Hit& a_hit)
{
    return a_hit.targetIsActor && !a_hit.targetOnPlayerSide && (a_hit.weapon || a_hit.projectile) &&
           a_hit.secondsSinceDeath >= kHitGraceSeconds;
}
