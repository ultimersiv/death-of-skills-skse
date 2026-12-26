#include "health.h"

#include "pch.h"

#include "health-math.h"

void DeathOfSkills::Health::Restore(RE::Actor* a_actor, RE::ActorValue a_value, float a_percent)
{
    auto* values = a_actor ? a_actor->AsActorValueOwner() : nullptr;
    if (!values)
    {
        return;
    }

    // the maximum counts fortify effects, which the permanent value leaves out
    const auto amount =
        HealthMath::RestoreAmount(values->GetActorValue(a_value), a_actor->GetActorValueMax(a_value), a_percent);
    if (amount > 0.0f)
    {
        values->RestoreActorValue(a_value, amount);
    }
}

void DeathOfSkills::Health::RestoreStaminaMagicka(RE::Actor* a_actor)
{
    Restore(a_actor, RE::ActorValue::kStamina, 100.0f);
    Restore(a_actor, RE::ActorValue::kMagicka, 100.0f);
}
