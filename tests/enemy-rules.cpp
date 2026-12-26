#include "enemy-rules.h"

#include <doctest/doctest.h>
#include <vector>

namespace
{
using namespace DeathOfSkills::EnemyRules;

constexpr float kRadius{1000.0f};
constexpr Settings kSettings{kRadius, true};

ActorFacts Bandit()
{
    ActorFacts facts;
    facts.hostileToPlayer   = true;
    facts.inCombat          = true;
    facts.targetsPlayerSide = true;
    facts.humanoid          = true;
    facts.distanceSq        = 500.0f * 500.0f;
    return facts;
}

ActorFacts Follower()
{
    ActorFacts facts;
    facts.playerSide = true;
    facts.inCombat   = true;
    facts.humanoid   = true;
    facts.distanceSq = 200.0f * 200.0f;
    return facts;
}
} // namespace

TEST_CASE("a hostile actor in range is calmed")
{
    CHECK(IsEnemy(Bandit(), kRadius));
    CHECK(ShouldCalm(Bandit(), kSettings));
}

TEST_CASE("a hostile actor not yet in combat is calmed before it notices")
{
    auto facts     = Bandit();
    facts.inCombat = false;
    CHECK(ShouldCalm(facts, kSettings));
}

TEST_CASE("a provoked neutral fighting the player is calmed")
{
    auto facts            = Bandit();
    facts.hostileToPlayer = false;
    CHECK(ShouldCalm(facts, kSettings));
}

TEST_CASE("a neutral fighting someone else is left alone")
{
    auto facts              = Bandit();
    facts.hostileToPlayer   = false;
    facts.targetsPlayerSide = false;
    CHECK_FALSE(ShouldCalm(facts, kSettings));
}

TEST_CASE("a peaceful bystander is left alone")
{
    ActorFacts facts;
    facts.distanceSq = 100.0f;
    CHECK_FALSE(ShouldCalm(facts, kSettings));
}

TEST_CASE("the dead are skipped")
{
    auto facts = Bandit();
    facts.dead = true;
    CHECK_FALSE(IsEnemy(facts, kRadius));
    CHECK_FALSE(ShouldCalm(facts, kSettings));
}

TEST_CASE("range is inclusive at the edge and excludes past it")
{
    auto facts       = Bandit();
    facts.distanceSq = kRadius * kRadius;
    CHECK(ShouldCalm(facts, kSettings));
    facts.distanceSq = kRadius * kRadius + 1.0f;
    CHECK_FALSE(ShouldCalm(facts, kSettings));
}

TEST_CASE("a zero radius reaches nobody")
{
    CHECK_FALSE(InRange(Bandit(), 0.0f));
}

TEST_CASE("fighting followers are calmed when the setting is on")
{
    CHECK(ShouldCalm(Follower(), kSettings));
    CHECK_FALSE(ShouldCalm(Follower(), Settings{kRadius, false}));
}

TEST_CASE("idle followers are left alone")
{
    auto facts     = Follower();
    facts.inCombat = false;
    CHECK_FALSE(ShouldCalm(facts, kSettings));
}

TEST_CASE("followers never count as enemies, so their health is not touched")
{
    auto facts            = Follower();
    facts.hostileToPlayer = true;
    CHECK_FALSE(IsEnemy(facts, kRadius));
}

TEST_CASE("a far follower is left alone")
{
    auto facts       = Follower();
    facts.distanceSq = 5000.0f * 5000.0f;
    CHECK_FALSE(ShouldCalm(facts, kSettings));
}

TEST_CASE("an enemy the player attacks is left to fight back")
{
    auto facts             = Bandit();
    facts.attackedByPlayer = true;
    CHECK_FALSE(ShouldCalm(facts, kSettings));
}

TEST_CASE("an enemy the player attacked still counts as an enemy")
{
    auto facts             = Bandit();
    facts.attackedByPlayer = true;
    CHECK(IsEnemy(facts, kRadius));
}

TEST_CASE("enemies the player has not hit stay calm while the player fights another")
{
    Settings settings{kRadius, true};
    settings.playerFighting = true;
    CHECK(ShouldCalm(Bandit(), settings));
}

TEST_CASE("followers may fight again once the player does")
{
    Settings settings{kRadius, true};
    settings.playerFighting = true;
    CHECK_FALSE(ShouldCalm(Follower(), settings));
}

TEST_CASE("a follower's calm comes off once the player fights")
{
    Settings settings{kRadius, true};
    CHECK_FALSE(ShouldLiftCalm(Follower(), settings));
    settings.playerFighting = true;
    CHECK(ShouldLiftCalm(Follower(), settings));
}

TEST_CASE("a follower's calm comes off when calming followers is switched off")
{
    CHECK(ShouldLiftCalm(Follower(), Settings{kRadius, false}));
}

TEST_CASE("an enemy's calm comes off only once the player hits it")
{
    Settings settings{kRadius, true};
    settings.playerFighting = true;
    auto facts              = Bandit();
    CHECK_FALSE(ShouldLiftCalm(facts, settings));
    facts.attackedByPlayer = true;
    CHECK(ShouldLiftCalm(facts, settings));
}

TEST_CASE("the nearest enemy fighting the player is picked")
{
    auto far          = Bandit();
    far.targetsPlayer = true;
    far.distanceSq    = 900.0f * 900.0f;
    auto near         = far;
    near.distanceSq   = 300.0f * 300.0f;
    const std::vector<ActorFacts> actors{far, near};
    CHECK(PickGoldTaker(actors, false) == 1);
}

TEST_CASE("an enemy too far from the body to have taken the gold takes none")
{
    auto archer          = Bandit();
    archer.targetsPlayer = true;
    archer.distanceSq    = kGoldReach * kGoldReach;
    std::vector<ActorFacts> actors{archer};
    CHECK(PickGoldTaker(actors, false) == 0);
    actors.front().distanceSq += 1.0f;
    CHECK_FALSE(PickGoldTaker(actors, false).has_value());
}

TEST_CASE("only an enemy fighting the player itself is picked")
{
    auto onFollower          = Bandit();
    onFollower.targetsPlayer = false;
    auto summon              = Bandit();
    summon.targetsPlayer     = true;
    summon.summoned          = true;
    auto idle                = Bandit();
    idle.targetsPlayer       = true;
    idle.inCombat            = false;
    auto follower            = Follower();
    follower.targetsPlayer   = true;
    const std::vector<ActorFacts> actors{onFollower, summon, idle, follower};
    CHECK_FALSE(PickGoldTaker(actors, false).has_value());
}

TEST_CASE("the nearest live enemy takes the gold, never a body")
{
    auto killer          = Bandit();
    killer.targetsPlayer = true;
    killer.dead          = true;
    killer.distanceSq    = 50.0f * 50.0f;
    auto bandit          = Bandit();
    bandit.targetsPlayer = true;
    bandit.distanceSq    = 600.0f * 600.0f;
    const std::vector<ActorFacts> actors{killer, bandit};
    CHECK(PickGoldTaker(actors, false) == 1);
}

TEST_CASE("nothing taken by summons, essential actors or the player's side could be won back")
{
    auto summon     = Bandit();
    summon.summoned = true;
    auto jarl       = Bandit();
    jarl.essential  = true;
    CHECK_FALSE(CanWinBack(summon));
    CHECK_FALSE(CanWinBack(jarl));
    CHECK_FALSE(CanWinBack(Follower()));
    CHECK(CanWinBack(Bandit()));
}

TEST_CASE("dead and essential attackers are not picked")
{
    auto dead          = Bandit();
    dead.targetsPlayer = true;
    dead.dead          = true;
    auto jarl          = Bandit();
    jarl.targetsPlayer = true;
    jarl.essential     = true;
    const std::vector<ActorFacts> actors{dead, jarl};
    CHECK_FALSE(PickGoldTaker(actors, false).has_value());
}

TEST_CASE("nobody is picked when no one is around")
{
    CHECK_FALSE(PickGoldTaker(std::vector<ActorFacts>{}, false).has_value());
}

TEST_CASE("a sword or arrow hit on an enemy after the death counts as fighting")
{
    Hit hit;
    hit.targetIsActor     = true;
    hit.weapon            = true;
    hit.secondsSinceDeath = 3.0f;
    CHECK(CountsAsAttack(hit));
    hit.weapon     = false;
    hit.projectile = true;
    CHECK(CountsAsAttack(hit));
}

TEST_CASE("a cloak spell, a follower or a dummy hit does not count")
{
    Hit cloak;
    cloak.targetIsActor     = true;
    cloak.secondsSinceDeath = 3.0f;
    CHECK_FALSE(CountsAsAttack(cloak));

    Hit follower                = cloak;
    follower.weapon             = true;
    follower.targetOnPlayerSide = true;
    CHECK_FALSE(CountsAsAttack(follower));

    Hit dummy           = cloak;
    dummy.weapon        = true;
    dummy.targetIsActor = false;
    CHECK_FALSE(CountsAsAttack(dummy));
}

TEST_CASE("a hit landing just after the death does not count")
{
    Hit arrow;
    arrow.targetIsActor     = true;
    arrow.projectile        = true;
    arrow.secondsSinceDeath = 0.4f;
    CHECK_FALSE(CountsAsAttack(arrow));
}

TEST_CASE("a live dragon fighting the player takes a soul")
{
    auto dragon   = Bandit();
    dragon.dragon = true;
    CHECK(TakesDragonSoul(dragon));

    auto circling            = dragon;
    circling.hostileToPlayer = false;
    circling.targetsPlayer   = true;
    CHECK(TakesDragonSoul(circling));
}

TEST_CASE("a dead, summoned, essential, friendly or allied dragon takes no soul, and neither does anyone else")
{
    auto dragon   = Bandit();
    dragon.dragon = true;

    auto dead                = dragon;
    dead.dead                = true;
    auto summoned            = dragon;
    summoned.summoned        = true;
    auto alduin              = dragon;
    alduin.essential         = true;
    auto friendly            = dragon;
    friendly.hostileToPlayer = false;
    auto ally                = Follower();
    ally.dragon              = true;
    CHECK_FALSE(TakesDragonSoul(dead));
    CHECK_FALSE(TakesDragonSoul(summoned));
    CHECK_FALSE(TakesDragonSoul(alduin));
    CHECK_FALSE(TakesDragonSoul(friendly));
    CHECK_FALSE(TakesDragonSoul(ally));
    CHECK_FALSE(TakesDragonSoul(Bandit()));
}

TEST_CASE("a beast fighting the player takes no gold unless creatures may")
{
    auto wolf          = Bandit();
    wolf.humanoid      = false;
    wolf.targetsPlayer = true;
    const std::vector<ActorFacts> actors{wolf};
    CHECK_FALSE(PickGoldTaker(actors, false).has_value());
    CHECK(PickGoldTaker(actors, true) == 0);
}

TEST_CASE("the nearest person fighting the player is picked over a nearer beast")
{
    auto wolf            = Bandit();
    wolf.humanoid        = false;
    wolf.targetsPlayer   = true;
    wolf.distanceSq      = 100.0f * 100.0f;
    auto bandit          = Bandit();
    bandit.targetsPlayer = true;
    bandit.distanceSq    = 900.0f * 900.0f;
    const std::vector<ActorFacts> actors{wolf, bandit};
    CHECK(PickGoldTaker(actors, false) == 1);
    CHECK(PickGoldTaker(actors, true) == 0);
}

TEST_CASE("a dragon takes a soul whether or not creatures may take gold")
{
    auto dragon     = Bandit();
    dragon.dragon   = true;
    dragon.humanoid = false;
    CHECK(TakesDragonSoul(dragon));
}

TEST_CASE("dragons and bosses keep their wounds unless the setting heals them")
{
    auto dragon   = Bandit();
    dragon.dragon = true;
    auto chief    = Bandit();
    chief.boss    = true;
    CHECK_FALSE(KeepsWounds(Bandit(), false));
    CHECK(KeepsWounds(dragon, false));
    CHECK(KeepsWounds(chief, false));
    CHECK_FALSE(KeepsWounds(dragon, true));
    CHECK_FALSE(KeepsWounds(chief, true));
}
