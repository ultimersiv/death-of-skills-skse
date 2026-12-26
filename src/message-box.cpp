#include "message-box.h"

#include "pch.h"

#include <map>

namespace
{
struct Answer
{
    std::uint64_t generation;
    std::uint64_t box;
    std::uint8_t button;
};

// bumped on every load, so a box answered after it does nothing
std::atomic<std::uint64_t> g_generation{0};
// ours that are queued or showing; their callbacks may run off the main thread
std::atomic<std::int32_t> g_open{0};

std::mutex g_lock;
std::vector<Answer> g_answers;

// main thread only
std::uint64_t g_nextBox{1};
std::map<std::uint64_t, std::function<void(std::size_t)>> g_handlers;

class Callback : public RE::IMessageBoxCallback
{
  public:
    Callback(std::uint64_t a_generation, std::uint64_t a_box)
        : m_generation(a_generation),
          m_box(a_box)
    {
    }

    void operator()(std::uint8_t a_button) override
    {
        if (m_generation != g_generation.load())
        {
            return;
        }
        // above zero only: a load in between already let it go
        auto open = g_open.load();
        while (open > 0 && !g_open.compare_exchange_weak(open, open - 1))
        {
        }
        const std::scoped_lock lock{g_lock};
        g_answers.push_back({m_generation, m_box, a_button});
    }

  private:
    std::uint64_t m_generation;
    std::uint64_t m_box;
};

bool Queue(const std::string& a_text, std::span<const std::string> a_buttons, std::uint64_t a_box)
{
    auto* manager = RE::MessageDataFactoryManager::GetSingleton();
    auto* strings = RE::InterfaceStrings::GetSingleton();
    auto* creator = manager && strings ? manager->GetCreator<RE::MessageBoxData>(strings->messageBoxData) : nullptr;
    auto* data    = creator ? creator->Create() : nullptr;
    if (!data)
    {
        logs::error("could not make a message box");
        return false;
    }

    data->bodyText = std::string_view{a_text};
    for (const auto& button : a_buttons)
    {
        data->buttonText.push_back(RE::BSString{std::string_view{button}});
    }
    data->callback = RE::make_smart<Callback>(g_generation.load(), a_box);
    // as Debug.MessageBox has them; the game ignores vertical buttons and cancelling (tested in game)
    data->warningType       = RE::WARNING_TYPES::kScripts;
    data->menuDepth         = RE::UI_DEPTH_PRIORITY::kMessage;
    data->buttonPressOffset = 0;
    data->useHtml           = false;

    ++g_open;
    RE::MessageBoxMenu::QueueMessage(data);
    return true;
}
} // namespace

bool DeathOfSkills::Boxes::Ask(const std::string& a_text, std::span<const std::string> a_buttons,
                               std::function<void(std::size_t)> a_onPressed)
{
    const auto box = g_nextBox++;
    if (!Queue(a_text, a_buttons, box))
    {
        return false;
    }
    g_handlers.emplace(box, std::move(a_onPressed));
    return true;
}

bool DeathOfSkills::Boxes::Show(const std::string& a_text)
{
    const auto* setting = RE::GameSettingCollection::GetSingleton()->GetSetting("sOk");
    const std::string ok{setting && setting->GetString() ? setting->GetString() : "OK"};
    return Queue(a_text, std::span{&ok, 1}, g_nextBox++);
}

bool DeathOfSkills::Boxes::IsOpen()
{
    return g_open.load() > 0;
}

void DeathOfSkills::Boxes::Tick()
{
    std::vector<Answer> answers;
    {
        const std::scoped_lock lock{g_lock};
        answers.swap(g_answers);
    }

    for (const auto& answer : answers)
    {
        if (answer.generation != g_generation.load())
        {
            continue;
        }
        const auto handler = g_handlers.find(answer.box);
        if (handler == g_handlers.end())
        {
            continue;
        }
        auto onPressed = std::move(handler->second);
        g_handlers.erase(handler);
        onPressed(answer.button);
    }
}

void DeathOfSkills::Boxes::OnGameLoaded()
{
    ++g_generation;
    g_open = 0;
    g_handlers.clear();
    const std::scoped_lock lock{g_lock};
    g_answers.clear();
}
