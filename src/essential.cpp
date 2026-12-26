#include "essential.h"

#include "pch.h"

namespace
{
using Cause = DeathOfSkills::Essential::Cause;

struct Source
{
    bool base{false};
    const RE::TESQuest* quest{nullptr};
    const RE::BGSBaseAlias* alias{nullptr};

    bool operator==(const Source&) const = default;
};

// read by GetDeathState, which can run off the main thread
std::atomic<bool> g_essential{false};

// main thread only
std::optional<Source> g_source;

// the menu reads it from the render thread
std::mutex g_reasonLock;
std::optional<Cause> g_reason;

// form and alias flags, not the actor's: Death Defiance System hooks how the actor's is set
std::optional<Source> Find(const RE::Actor* a_actor)
{
    const auto* base = a_actor->GetActorBase();
    if (base && base->IsEssential())
    {
        return Source{true};
    }

    const auto* aliases = a_actor->extraList.GetByType<RE::ExtraAliasInstanceArray>();
    if (!aliases)
    {
        return std::nullopt;
    }

    const RE::BSReadLockGuard locker{aliases->lock};
    for (const auto* instance : aliases->aliases)
    {
        if (instance && instance->alias && instance->alias->IsEssential())
        {
            return Source{false, instance->quest, instance->alias};
        }
    }
    return std::nullopt;
}

Cause CauseOf(const Source& a_source)
{
    if (a_source.base)
    {
        return Cause{.base = true};
    }
    const auto* editorID = a_source.quest ? a_source.quest->GetFormEditorID() : "";
    auto quest           = editorID && *editorID ? std::string{editorID}
                                                 : std::format("{:08X}", a_source.quest ? a_source.quest->GetFormID() : 0);
    return Cause{.alias = a_source.alias->aliasName.c_str(), .quest = std::move(quest)};
}
} // namespace

void DeathOfSkills::Essential::Update(RE::PlayerCharacter* a_player)
{
    const auto source = Find(a_player);
    g_essential       = source.has_value();
    if (source == g_source)
    {
        return;
    }
    g_source = source;

    std::optional<Cause> cause;
    if (source)
    {
        cause             = CauseOf(*source);
        const auto reason = Essential::Describe(*cause, DeathOfSkills::Translation::Defaults());
        // a base flag outlives the quest that set it, and turns the mod off for good
        if (source->base)
        {
            logs::warn("the player is essential through {}; deaths are left to the game until it is cleared", reason);
        }
        else
        {
            logs::info("the player is essential through {}; deaths are left to the game", reason);
        }
    }
    else
    {
        logs::info("the player is no longer essential");
    }

    const std::scoped_lock lock{g_reasonLock};
    g_reason = std::move(cause);
}

bool DeathOfSkills::Essential::LeftToGame()
{
    return g_essential;
}

bool DeathOfSkills::Essential::Flagged(const RE::Actor* a_actor)
{
    return a_actor && Find(a_actor).has_value();
}

std::optional<DeathOfSkills::Essential::Cause> DeathOfSkills::Essential::Reason()
{
    const std::scoped_lock lock{g_reasonLock};
    return g_reason;
}

std::string DeathOfSkills::Essential::Describe(const Cause& a_cause, const Translation::Table& a_text)
{
    using Translation::Key;
    return a_cause.base ? std::string{a_text.Get(Key::kMenuEssentialBase)}
                        : a_text.Fill(Key::kMenuEssentialAlias, {{"alias", a_cause.alias}, {"quest", a_cause.quest}});
}
