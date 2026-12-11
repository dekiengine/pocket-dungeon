#include "screen/Paper.h"

#include "common/Hot.h"
#include "render/SmoothText.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>

namespace Dungeon::Paper
{

namespace
{

using SmoothText::Rgb;

// Old paper: mostly the first, flecked with the others; browner at the edges.
constexpr std::array<uint16_t, 4> kPaper = { Rgb(224, 203, 160), Rgb(224, 203, 160), Rgb(214, 191, 146),
                                             Rgb(232, 213, 172) };
constexpr uint16_t kEdge = Rgb(150, 116, 74);
constexpr uint16_t kFold = Rgb(196, 172, 128);
constexpr uint16_t kInk = Rgb(56, 38, 28);
constexpr uint16_t kFaded = Rgb(142, 112, 78);
constexpr int kMostLines = 4;
constexpr std::size_t kLineLetters = 38;
constexpr int kLineGap = 22;
// paper round the words, left and right
constexpr int kMargin = 22;
// how far in from an edge the paper is browner
constexpr int kBurn = 9;
constexpr int kNarrowest = 150;

// A number that looks random, the same for the same `n`.
uint32_t Scramble(uint32_t n)
{
    n ^= n >> 15;
    n *= 0x2C1B3C6Du;
    n ^= n >> 12;
    n *= 0x297A2D39u;
    return n ^ (n >> 15);
}

// How far the paper's edge is eaten in at `along` it: torn in short runs.
int Rag(int along, int most, uint32_t salt)
{
    return static_cast<int>(Scramble(static_cast<uint32_t>(along / 3) + salt) % static_cast<uint32_t>(most + 1));
}

}

DUNGEON_HOT void Draw(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight, int width,
                      int height, const char* title, const char* text, const char* footer, bool hand)
{
    const auto& face = SmoothFont::kSmall;
    // The lines, and how wide the widest thing on the sheet is.
    std::array<std::string_view, kMostLines> lines{};
    int count = 0;
    int widest = title ? SmoothText::Width(title, face) + 8 : 0;
    for (std::string_view rest = text ? text : ""; !rest.empty() && count < kMostLines; ++count)
    {
        const std::size_t n = std::min({ rest.find('\n'), kLineLetters, rest.size() });
        lines[count] = rest.substr(0, n);
        rest.remove_prefix(n);
        if (!rest.empty() && rest.front() == '\n')
        {
            rest.remove_prefix(1);
        }
        widest = std::max(widest, SmoothText::Width(lines[count], face));
    }
    // The sheet, in the middle of the view.
    const int top = title ? 44 : 22;
    const int foot = footer ? 38 : 22;
    const int sheetWidth = std::max(widest + 2 * kMargin, kNarrowest);
    const int sheetHeight = top + count * kLineGap + foot;
    const int x0 = (width - sheetWidth) / 2;
    const int x1 = x0 + sheetWidth;
    const int y0 = (height - sheetHeight) / 2;
    const int y1 = y0 + sheetHeight;
    const int fold = y0 + sheetHeight / 2;
    const int from = std::max(clipLeft, 0);
    const int to = std::min(clipRight, width);
    for (int i = 0; i < rowCount; ++i)
    {
        const int y = firstRow + i;
        uint16_t* out = dst + i * stride;
        // The view goes dark behind the page: a quarter as bright, by a
        // shift (a blend for every pixel would cost frames).
        for (int x = from; x < to; ++x)
        {
            out[x] = static_cast<uint16_t>((out[x] >> 2) & 0x39E7);
        }
        if (y < y0 || y >= y1)
        {
            continue;
        }
        const int left = x0 + Rag(y, 2, 11);
        const int right = x1 - Rag(y, 2, 53);
        for (int x = std::max(left, from); x < right && x < to; ++x)
        {
            // Torn along the top a little, along the foot more.
            if (y < y0 + Rag(x, 2, 97) || y >= y1 - Rag(x, 4, 131))
            {
                continue;
            }
            uint16_t colour = kPaper[Scramble(static_cast<uint32_t>((x >> 1) * 977 + (y >> 1) * 131)) & 3];
            if (y == fold)
            {
                // folded once, long ago
                colour = kFold;
            }
            // Browner toward the nearest edge.
            const int near = std::min({ x - x0, x1 - 1 - x, y - y0, y1 - 1 - y });
            if (near < kBurn)
            {
                colour = SmoothText::Mix(colour, kEdge, (kBurn - near) * 150 / kBurn);
            }
            out[x] = colour;
        }
    }
    // The words, in ink.
    int y = y0 + 16;
    if (title)
    {
        SmoothText::Draw(dst, stride, firstRow, rowCount, clipLeft, clipRight,
                         (width - SmoothText::Width(title, face)) / 2, y, title, face, kInk, true);
        SmoothText::Fill(dst, stride, firstRow, rowCount, clipLeft, clipRight, x0 + kMargin - 6, y + 19,
                         x1 - kMargin + 6, y + 20, 0, kFaded);
        y += 28;
    }
    else
    {
        y += 6;
    }
    // A block of lines, its left edge where the widest line's would be.
    int block = 0;
    for (int i = 0; i < count; ++i)
    {
        block = std::max(block, SmoothText::Width(lines[i], face));
    }
    for (int i = 0; i < count; ++i)
    {
        SmoothText::Draw(dst, stride, firstRow, rowCount, clipLeft, clipRight, (width - block) / 2, y + i * kLineGap,
                         lines[i], face, kInk, hand);
    }
    if (footer)
    {
        SmoothText::Draw(dst, stride, firstRow, rowCount, clipLeft, clipRight,
                         (width - SmoothText::Width(footer, face)) / 2, y1 - 30, footer, face, kFaded, false);
    }
}

}
