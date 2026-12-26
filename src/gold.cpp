#include "gold.h"

#include "pch.h"

#include "gold-loss.h"
#include "language.h"

// windows.h renames it to GetObjectA
#undef GetObject

std::optional<DeathOfSkills::Gold::Taken> DeathOfSkills::Gold::Take(RE::PlayerCharacter* a_player, RE::Actor& a_taker,
                                                                    float a_percent, std::int32_t a_multiplier)
{
    auto* manager = RE::BGSDefaultObjectManager::GetSingleton();
    auto* gold    = manager ? manager->GetObject<RE::TESObjectMISC>(RE::DEFAULT_OBJECT::kGold) : nullptr;
    if (!a_player || !gold)
    {
        return std::nullopt;
    }

    const auto amount = GoldLoss::Amount(a_player->GetItemCount(gold), a_percent, a_multiplier);
    if (amount <= 0)
    {
        return std::nullopt;
    }

    a_player->RemoveItem(gold, amount, RE::ITEM_REMOVE_REASON::kStoreInContainer, nullptr, &a_taker);

    namespace Translation = DeathOfSkills::Translation;
    using Translation::Key;
    const auto& text = DeathOfSkills::Language::Text();

    const auto* name = a_taker.GetDisplayFullName();
    const auto named = name && *name;
    Taken taken{amount, named ? name : std::string{text.Get(Key::kDeathUnknownTaker)},
                std::string{text.Get(Key::kDeathGoldName)}};
    // a mod may have renamed it
    if (const auto* item = gold->GetName(); item && *item)
    {
        taken.item = item;
    }

    // the log stays English whatever the game's language
    const auto* logged = named ? name : Translation::Defaults().CStr(Key::kDeathUnknownTaker);
    logs::info("{} gold taken by {}", amount, logged);
    return taken;
}
