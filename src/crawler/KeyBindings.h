#pragma once

// The keys that can be changed, in the keys menu's order, what each one does,
// their names for that menu, and changing one: Enter on a line waits for its
// new key, and whichever line had that key takes the old one, so no two share.

#include "common/FixedString.h"
#include "game/GameTypes.h"

#include <array>
#include <cstdint>
#include <span>

namespace Dungeon
{

class KeyBindings
{
public:
    enum class Slot : uint8_t
    {
        Forward,
        Back,
        TurnLeft,
        TurnRight,
        StepLeft,
        StepRight,
        Use,
        Wait,
        Menu,
    };
    static constexpr int kCount = 9;
    using Name = FixedString<8>;

    KeyBindings() { Reset(); }

    /// Back to W S A D, Q C, E, Space and M.
    void Reset();
    /// Takes all of `keys`, in slot order, when none is missing (0).
    void Restore(std::span<const uint32_t, kCount> keys);
    std::span<const uint32_t, kCount> Keys() const { return m_Keys; }

    bool Is(Slot slot, uint32_t key) const { return m_Keys[static_cast<int>(slot)] == key; }
    /// What `key` does when it is one of these, or Action::None.
    Action ActionFor(uint32_t key) const;

    /// The line waiting for its new key, or -1.
    int Waiting() const { return m_Waiting; }
    void WaitFor(int slot) { m_Waiting = slot; }
    void StopWaiting() { m_Waiting = -1; }
    /// Gives the waiting line `key`; the line that had it takes the old one.
    void Rebind(uint32_t key);

    /// Each line's key as the keys menu shows it: "Space", a capital, "#300".
    std::span<const Name, kCount> Names();

private:
    std::array<uint32_t, kCount> m_Keys{};
    std::array<Name, kCount> m_Names{};
    int m_Waiting = -1;
};

}
