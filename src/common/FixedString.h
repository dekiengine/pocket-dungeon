#pragma once

// A string of at most Capacity - 1 characters that lives in place, with no
// heap: the game's lines are short and change every frame, and on the PicoCalc
// the heap is too precious for them. Always ends in a '\0', so CStr() can be
// handed to code that wants one.

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <type_traits>

namespace Dungeon
{

// The work of every FixedString, done once for all of them rather than copied
// into each place that adds to one: on the PicoCalc the flash counts.

/// Appends `text` to the `length` characters in `chars`, as much as fits
/// before the '\0' that ends them, and returns the new length.
std::uint16_t AppendText(std::span<char> chars, std::uint16_t length, std::string_view text);
/// The same for `value`, in decimal.
std::uint16_t AppendNumberText(std::span<char> chars, std::uint16_t length, long long value);

template <std::size_t Capacity>
class FixedString
{
    static_assert(Capacity > 1 && Capacity <= 65536, "room for a character and the '\\0', and a 16-bit length");

public:
    FixedString() = default;
    FixedString(std::string_view text) { Assign(text); }

    static constexpr std::size_t MaxLength() { return Capacity - 1; }

    /// Replaces the text; what does not fit is cut off.
    FixedString& Assign(std::string_view text)
    {
        m_Length = 0;
        return Append(text);
    }

    FixedString& Append(std::string_view text)
    {
        m_Length = AppendText(m_Chars, m_Length, text);
        return *this;
    }

    FixedString& Append(char letter) { return Append(std::string_view(&letter, 1)); }

    /// Appends `value` in decimal.
    FixedString& AppendNumber(long long value)
    {
        m_Length = AppendNumberText(m_Chars, m_Length, value);
        return *this;
    }

    /// Replaces the text with `parts` one after another: words, characters and
    /// whole numbers (in decimal), as in Compose("HP ", hp, "."). What does
    /// not fit is cut off.
    template <typename... Parts>
    FixedString& Compose(const Parts&... parts)
    {
        Clear();
        (AppendPart(parts), ...);
        return *this;
    }

    void Clear()
    {
        m_Length = 0;
        m_Chars[0] = '\0';
    }

    bool Empty() const { return m_Length == 0; }
    std::size_t Length() const { return m_Length; }
    std::string_view View() const { return { m_Chars.data(), m_Length }; }
    const char* CStr() const { return m_Chars.data(); }
    operator std::string_view() const { return View(); }

    char& operator[](std::size_t i) { return m_Chars[i]; }
    char operator[](std::size_t i) const { return m_Chars[i]; }

private:
    template <typename Part>
    void AppendPart(const Part& part)
    {
        static_assert(!std::is_same_v<Part, bool>, "say what a flag means in words");
        if constexpr (std::is_same_v<Part, char>)
        {
            Append(part);
        }
        else if constexpr (std::is_integral_v<Part> || std::is_enum_v<Part>)
        {
            AppendNumber(static_cast<long long>(part));
        }
        else
        {
            Append(std::string_view(part));
        }
    }

    std::array<char, Capacity> m_Chars{};
    // Two bytes: the game keeps many of these, and every byte of it counts.
    std::uint16_t m_Length = 0;
};

}
