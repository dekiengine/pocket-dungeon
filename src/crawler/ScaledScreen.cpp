#include "crawler/ScaledScreen.h"

#include <algorithm>

namespace Dungeon::ScaledScreen
{

namespace
{

// RGB565 to 0xAARRGGBB, the top bits of each channel copied into the new low
// ones so white stays white.
uint32_t Widen(uint16_t colour)
{
    const uint32_t r = (colour >> 11) & 31;
    const uint32_t g = (colour >> 5) & 63;
    const uint32_t b = colour & 31;
    return 0xFF000000u | (((r << 3) | (r >> 2)) << 16) | (((g << 2) | (g >> 4)) << 8) | ((b << 3) | (b >> 2));
}

}

void Copy(std::span<const uint16_t> screen, int width, int height, const Placement& placed, const Area& area,
          void* frame, int frameWidth, bool wide)
{
    const float sx = width / (placed.right - placed.left);
    const float sy = height / (placed.bottom - placed.top);
    // The screen's column for each of the frame's, nearest first.
    const auto column = [&](int x) { return std::min(width - 1, static_cast<int>((x + 0.5f - placed.left) * sx)); };
    for (int y = area.y0; y < area.y1; ++y)
    {
        const int from = std::min(height - 1, static_cast<int>((y + 0.5f - placed.top) * sy));
        const std::span<const uint16_t> in = screen.subspan(static_cast<size_t>(from) * width, width);
        if (wide)
        {
            uint32_t* out = static_cast<uint32_t*>(frame) + y * frameWidth;
            for (int x = area.x0; x < area.x1; ++x)
            {
                out[x] = Widen(in[column(x)]);
            }
        }
        else
        {
            uint16_t* out = static_cast<uint16_t*>(frame) + y * frameWidth;
            for (int x = area.x0; x < area.x1; ++x)
            {
                out[x] = in[column(x)];
            }
        }
    }
}

}
