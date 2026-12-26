#include "events.h"

#include "pch.h"

#include "config.h"
#include "dragons.h"
#include "enemies.h"
#include "forms.h"
#include "recovery.h"
#include "streak.h"

namespace
{
namespace Config = DeathOfSkills::Config;

bool IsPlayer(const RE::TESObjectREFR* a_ref)
{
    return a_ref && a_ref->IsPlayerRef();
}

class EventSink : public RE::BSTEventSink<RE::TESSleepStartEvent>,
                  public RE::BSTEventSink<RE::TESSleepStopEvent>,
                  public RE::BSTEventSink<RE::TESMagicEffectApplyEvent>,
                  public RE::BSTEventSink<RE::TESEquipEvent>,
                  public RE::BSTEventSink<RE::TESHitEvent>,
                  public RE::BSTEventSink<RE::TESDeathEvent>
{
  public:
    static EventSink* GetSingleton()
    {
        static EventSink singleton;
        return &singleton;
    }

    // the start event carries nothing readable, so the calendar times the sleep
    RE::BSEventNotifyControl ProcessEvent(const RE::TESSleepStartEvent*,
                                          RE::BSTEventSource<RE::TESSleepStartEvent>*) override
    {
        if (const auto* calendar = RE::Calendar::GetSingleton())
        {
            m_sleepStart = calendar->GetHoursPassed();
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    RE::BSEventNotifyControl ProcessEvent(const RE::TESSleepStopEvent* a_event,
                                          RE::BSTEventSource<RE::TESSleepStopEvent>*) override
    {
        const auto* calendar = RE::Calendar::GetSingleton();
        if (a_event && calendar && m_sleepStart && Config::resetOnSleep.GetValue())
        {
            const auto hours = calendar->GetHoursPassed() - *m_sleepStart;
            if (DeathOfSkills::Streak::SleepResets(hours, a_event->interrupted, Config::MinSleepHours()))
            {
                DeathOfSkills::Recovery::OnFullSleep();
            }
        }
        m_sleepStart.reset();
        return RE::BSEventNotifyControl::kContinue;
    }

    RE::BSEventNotifyControl ProcessEvent(const RE::TESMagicEffectApplyEvent* a_event,
                                          RE::BSTEventSource<RE::TESMagicEffectApplyEvent>*) override
    {
        if (!a_event || !IsPlayer(a_event->target.get()) || !Config::resetOnCure.GetValue())
        {
            return RE::BSEventNotifyControl::kContinue;
        }

        const auto* effect = RE::TESForm::LookupByID<RE::EffectSetting>(a_event->magicEffect);
        if (!effect)
        {
            return RE::BSEventNotifyControl::kContinue;
        }

        // without KID there is no keyword to hand out, so any cure disease effect counts
        const auto* keyword = DeathOfSkills::Forms::ResetKeyword();
        if (keyword ? effect->HasKeyword(keyword)
                    : effect->GetArchetype() == RE::EffectSetting::Archetype::kCureDisease)
        {
            DeathOfSkills::Recovery::ResetStreak("cure");
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    RE::BSEventNotifyControl ProcessEvent(const RE::TESEquipEvent* a_event,
                                          RE::BSTEventSource<RE::TESEquipEvent>*) override
    {
        if (!a_event || !a_event->equipped || !IsPlayer(a_event->actor.get()) || !Config::resetOnCure.GetValue())
        {
            return RE::BSEventNotifyControl::kContinue;
        }

        // a potion tagged on its own record rather than through its effects
        const auto* keyword = DeathOfSkills::Forms::ResetKeyword();
        const auto* potion  = RE::TESForm::LookupByID<RE::AlchemyItem>(a_event->baseObject);
        if (keyword && potion && potion->HasKeyword(keyword))
        {
            DeathOfSkills::Recovery::ResetStreak("potion");
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    RE::BSEventNotifyControl ProcessEvent(const RE::TESHitEvent* a_event, RE::BSTEventSource<RE::TESHitEvent>*) override
    {
        if (a_event && IsPlayer(a_event->cause.get()) && a_event->target && !IsPlayer(a_event->target.get()))
        {
            DeathOfSkills::Enemies::OnPlayerHit(a_event->target.get(), a_event->source, a_event->projectile);
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    // both the dying and the dead event come here; a dragon gives its souls back only once
    RE::BSEventNotifyControl ProcessEvent(const RE::TESDeathEvent* a_event,
                                          RE::BSTEventSource<RE::TESDeathEvent>*) override
    {
        if (a_event)
        {
            DeathOfSkills::Dragons::OnDeath(a_event->actorDying.get());
        }
        return RE::BSEventNotifyControl::kContinue;
    }

  private:
    std::optional<float> m_sleepStart;
};
} // namespace

void DeathOfSkills::Events::Register()
{
    auto* source = RE::ScriptEventSourceHolder::GetSingleton();
    if (!source)
    {
        logs::error("no script event source; sleep and cures will not reset the streak, hits will not end the calm, "
                    "and dragons will not give souls back when they die");
        return;
    }

    auto* sink = EventSink::GetSingleton();
    source->AddEventSink<RE::TESSleepStartEvent>(sink);
    source->AddEventSink<RE::TESSleepStopEvent>(sink);
    source->AddEventSink<RE::TESMagicEffectApplyEvent>(sink);
    source->AddEventSink<RE::TESEquipEvent>(sink);
    source->AddEventSink<RE::TESHitEvent>(sink);
    source->AddEventSink<RE::TESDeathEvent>(sink);
}
