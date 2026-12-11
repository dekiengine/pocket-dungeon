#include "common/FixedString.h"

#include <algorithm>
#include <charconv>

namespace Dungeon
{

std::uint16_t AppendText(std::span<char> chars, std::uint16_t length, std::string_view text)
{
    const std::size_t count = std::min(text.size(), chars.size() - 1 - length);
    std::copy_n(text.begin(), count, chars.begin() + length);
    const std::size_t end = length + count;
    chars[end] = '\0';
    return static_cast<std::uint16_t>(end);
}

std::uint16_t AppendNumberText(std::span<char> chars, std::uint16_t length, long long value)
{
    // Room for any whole number in decimal, its sign too.
    std::array<char, 24> digits{};
    const auto [end, error] = std::to_chars(digits.data(), digits.data() + digits.size(), value);
    const std::string_view text(digits.data(), static_cast<std::size_t>(end - digits.data()));
    return AppendText(chars, length, text);
}

}
