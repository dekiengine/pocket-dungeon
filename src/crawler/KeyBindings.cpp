#include "crawler/KeyBindings.h"

#include "Keys.h"

#include <algorithm>

namespace Dungeon
{

namespace
{

namespace Keys = DekiInput::Keys;

constexpr std::array<uint32_t, KeyBindings::kCount> kDefaultKeys{
    Keys::W, Keys::S, Keys::A, Keys::D, Keys::Q, Keys::C, Keys::E, Keys::Space, Keys::M,
};

constexpr std::array<Action, KeyBindings::kCount> kActions{
    Action::Forward,     Action::Back,     Action::TurnLeft, Action::TurnRight, Action::StrafeLeft,
    Action::StrafeRight, Action::Interact, Action::Wait,     Action::OpenMenu,
};

}

void KeyBindings::Reset()
{
    m_Keys = kDefaultKeys;
}

void KeyBindings::Restore(std::span<const uint32_t, kCount> keys)
{
    if (std::ranges::none_of(keys, [](uint32_t key) { return key == 0; }))
    {
        std::ranges::copy(keys, m_Keys.begin());
    }
}

Action KeyBindings::ActionFor(uint32_t key) const
{
    // The last line with it, should a save have given two lines one key.
    for (int i = kCount - 1; i >= 0; --i)
    {
        if (m_Keys[i] == key)
        {
            return kActions[i];
        }
    }
    return Action::None;
}

void KeyBindings::Rebind(uint32_t key)
{
    if (m_Waiting < 0)
    {
        return;
    }
    const uint32_t old = m_Keys[m_Waiting];
    std::ranges::replace(m_Keys, key, old);
    m_Keys[m_Waiting] = key;
}

std::span<const KeyBindings::Name, KeyBindings::kCount> KeyBindings::Names()
{
    for (int i = 0; i < kCount; ++i)
    {
        const uint32_t key = m_Keys[i];
        Name& name = m_Names[i];
        if (key == Keys::Space)
        {
            name.Assign("Space");
        }
        else if (key == Keys::Tab)
        {
            name.Assign("Tab");
        }
        else if (key == Keys::Backspace)
        {
            name.Assign("Back");
        }
        else if (key > 32 && key < 127)
        {
            // A letter shows as its capital.
            const char letter = static_cast<char>(key >= 'a' && key <= 'z' ? key - 'a' + 'A' : key);
            name.Assign(std::string_view(&letter, 1));
        }
        else
        {
            name.Assign("#").AppendNumber(key);
        }
    }
    return m_Names;
}

}
