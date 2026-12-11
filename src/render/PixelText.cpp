#include "render/PixelText.h"

#include "render/Font.gen.h"

#include <algorithm>
#include <array>
#include <cstddef>

namespace Dungeon::PixelText
{

namespace
{

// A shift of a pass, in font pixels.
struct Offset
{
    int dx = 0;
    int dy = 0;
};

// The outline's passes: a font pixel each way round.
constexpr std::array<Offset, 8> kAround = {
    { { -1, -1 }, { 0, -1 }, { 1, -1 }, { -1, 0 }, { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 } }
};

// One pass of the letters in one colour (or the gradient), shifted by
// (dx, dy) font pixels.
void Pass(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight, int x, int y,
          std::string_view text, int scale, uint16_t colour, const uint16_t* gradient, int dx, int dy)
{
    x += dx * scale;
    y += dy * scale;
    const int height = Font::kHeight * scale;
    const int top = std::max(y, firstRow);
    const int bottom = std::min(y + height, firstRow + rowCount);
    for (int row = top; row < bottom; ++row)
    {
        const int gy = (row - y) / scale;
        const uint16_t c = gradient ? gradient[gy] : colour;
        uint16_t* out = dst + (row - firstRow) * stride;
        const int letterWidth = Font::kWidth * scale;
        for (std::size_t i = 0; i < text.size(); ++i)
        {
            const int code = static_cast<unsigned char>(text[i]);
            const int letterX = x + static_cast<int>(i) * letterWidth;
            if (code < Font::kFirst || code > Font::kLast || letterX >= clipRight || letterX + letterWidth <= clipLeft)
            {
                continue;
            }
            const uint8_t bits = Font::kGlyphs[code - Font::kFirst][gy];
            for (int bx = 0; bits != 0 && bx < Font::kWidth; ++bx)
            {
                if ((bits & (1 << (Font::kWidth - 1 - bx))) == 0)
                {
                    continue;
                }
                const int px = letterX + bx * scale;
                for (int s = 0; s < scale; ++s)
                {
                    if (px + s >= clipLeft && px + s < clipRight)
                    {
                        out[px + s] = c;
                    }
                }
            }
        }
    }
}

}

int Width(std::string_view text, int scale)
{
    return static_cast<int>(text.size()) * Font::kWidth * scale;
}

int Height(int scale)
{
    return Font::kHeight * scale;
}

void Draw(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight, int x, int y,
          std::string_view text, const Style& style)
{
    const int s = std::max(style.scale, 1);
    // Rows the text cannot touch (with its outline and shadow) cost nothing.
    if (y + (Font::kHeight + 2) * s <= firstRow || y - s >= firstRow + rowCount)
    {
        return;
    }
    if (style.shadowed)
    {
        Pass(dst, stride, firstRow, rowCount, clipLeft, clipRight, x, y, text, s, style.shadow, nullptr, 2, 2);
    }
    if (style.outlined)
    {
        for (const Offset& d : kAround)
        {
            Pass(dst, stride, firstRow, rowCount, clipLeft, clipRight, x, y, text, s, style.outline, nullptr, d.dx,
                 d.dy);
        }
    }
    Pass(dst, stride, firstRow, rowCount, clipLeft, clipRight, x, y, text, s, style.colour, style.gradient, 0, 0);
}

}
