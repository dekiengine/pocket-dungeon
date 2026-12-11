#pragma once

// The game's screen drawn into a frame that is not its own (the editor's Scene
// View, a camera zoomed or moved): scaled to where it lands, and widened to
// 32-bit pixels when the frame has them.

#include <cstdint>
#include <span>

namespace Dungeon::ScaledScreen
{

/// Where the screen lands in the frame, in the frame's pixels (fractions
/// allowed).
struct Placement
{
    float left = 0.0f;
    float top = 0.0f;
    float right = 0.0f;
    float bottom = 0.0f;
};

/// The frame's pixels to fill: columns [x0, x1) of rows [y0, y1).
struct Area
{
    int x0 = 0;
    int y0 = 0;
    int x1 = 0;
    int y1 = 0;
};

/// Copies `screen` (`width` by `height` RGB565 pixels, row by row) into
/// `area` of `frame`, a frame `frameWidth` pixels across whose pixels are
/// RGB565, or ARGB8888 when `wide`.
void Copy(std::span<const uint16_t> screen, int width, int height, const Placement& placed, const Area& area,
          void* frame, int frameWidth, bool wide);

}
