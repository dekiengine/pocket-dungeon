#include "screen/MessageCard.h"

#include "common/Hot.h"
#include "render/SmoothText.h"
#include "world/Village.h"

#include <algorithm>
#include <array>
#include <cstddef>

namespace Dungeon::MessageCard
{

namespace
{

using SmoothText::Rgb;

constexpr uint16_t kCardTint = Rgb(20, 24, 34);
constexpr uint16_t kCardBorder = Rgb(58, 66, 84);
constexpr uint16_t kText = Rgb(232, 234, 240);
constexpr uint16_t kAccent = Rgb(245, 182, 66);
constexpr int kPerLine = 38;
constexpr int kMostLines = 3;
constexpr std::size_t kLongestName = 14;

}

int SpeakerLength(std::string_view text)
{
    const std::size_t colon = text.find(": ");
    if (colon == std::string_view::npos || colon == 0 || colon > kLongestName)
    {
        return 0;
    }
    const int length = static_cast<int>(colon);
    const std::string_view speaker = text.substr(0, colon);
    const auto is = [&](std::string_view name) { return name == speaker; };
    if (is("Puddle") || is("Halvard") || is("Keeper") || is("Keeper (you)") || is("Hilde") || is("Leif") || is("Ulf"))
    {
        return length;
    }
    for (int b = 0; b < Village::kBuildings; ++b)
    {
        if (is(Village::KeeperName(b)))
        {
            return length;
        }
    }
    return 0;
}

int ShownMs(std::string_view text)
{
    const int name = SpeakerLength(text);
    return kShownMs + (name > 0 ? (static_cast<int>(text.size()) - name) * kTypeMs : 0);
}

int Typed(std::string_view text, int ageMs)
{
    // No more than there is to type: whatever counts the letters as they
    // come (their sound) stops when the last is out.
    const int letters = Letters(text);
    const int typed = ageMs / kTypeMs;
    return SpeakerLength(text) > 0 ? std::min(typed, letters) : 1000;
}

int Letters(std::string_view text)
{
    const int name = SpeakerLength(text);
    return static_cast<int>(text.size()) - (name > 0 ? name + 2 : 0);
}

DUNGEON_HOT void Draw(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight, int width,
                      int height, std::string_view text, int typed, bool waits)
{
    // Word-wrapped to the card. Someone speaking: the name on a tag, the
    // words after it.
    std::array<std::string_view, kMostLines> lines{};
    int count = 0;
    const int nameLength = SpeakerLength(text);
    const bool speech = nameLength > 0;
    std::string_view rest = text.substr(speech ? static_cast<std::size_t>(nameLength + 2) : 0);
    while (!rest.empty() && count < kMostLines)
    {
        while (!rest.empty() && rest.front() == ' ')
        {
            rest.remove_prefix(1);
        }
        const int length = static_cast<int>(rest.size());
        int take = length;
        if (length > kPerLine)
        {
            take = kPerLine;
            while (take > 0 && rest[static_cast<std::size_t>(take)] != ' ')
            {
                --take;
            }
            take = take > 0 ? take : kPerLine;
        }
        lines[count] = rest.substr(0, static_cast<std::size_t>(take));
        ++count;
        rest.remove_prefix(static_cast<std::size_t>(take));
    }
    const int lineHeight = SmoothFont::kSmall.height;
    const int y1 = height - 8;
    const int y0 = y1 - (count * lineHeight + (speech ? 20 : 12));
    const int x0 = 10;
    const int x1 = width - 10;
    SmoothText::Card(dst, stride, firstRow, rowCount, clipLeft, clipRight, x0, y0, x1, y1, 4, kCardTint, kCardBorder);
    int textY = y0 + 6;
    if (speech)
    {
        // The name on a tag across the box's top edge.
        const std::string_view name = text.substr(0, static_cast<std::size_t>(nameLength));
        const int tagWidth = SmoothText::Width(name, SmoothFont::kSmall) + 14;
        SmoothText::Fill(dst, stride, firstRow, rowCount, clipLeft, clipRight, x0 + 10, y0 - 9, x0 + 10 + tagWidth,
                         y0 + 9, 4, kAccent);
        SmoothText::Draw(dst, stride, firstRow, rowCount, clipLeft, clipRight, x0 + 17, y0 - 8, name,
                         SmoothFont::kSmall, kCardTint, true);
        textY = y0 + 14;
    }
    else
    {
        // An accent stripe down its left.
        SmoothText::Fill(dst, stride, firstRow, rowCount, clipLeft, clipRight, x0 + 4, y0 + 5, x0 + 7, y1 - 5, 1,
                         kAccent);
    }
    if (waits)
    {
        // Waiting for a key: a mark in the corner.
        SmoothText::Fill(dst, stride, firstRow, rowCount, clipLeft, clipRight, x1 - 16, y1 - 11, x1 - 8, y1 - 9, 0,
                         kAccent);
        SmoothText::Fill(dst, stride, firstRow, rowCount, clipLeft, clipRight, x1 - 14, y1 - 9, x1 - 10, y1 - 7, 0,
                         kAccent);
    }
    for (int i = 0; i < count && typed > 0; ++i)
    {
        const int length = static_cast<int>(lines[i].size());
        const std::string_view shown = lines[i].substr(0, static_cast<std::size_t>(std::min(typed, length)));
        typed -= length;
        SmoothText::Draw(dst, stride, firstRow, rowCount, clipLeft, clipRight, x0 + 14, textY + i * lineHeight,
                         shown, SmoothFont::kSmall, kText);
    }
}

}
