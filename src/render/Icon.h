#pragma once

// A texture drawn flat at its own size, in its brightest palette: an icon in
// a menu or the HUD. Into rows of RGB565, part of a frame at a time.

#include "render/Raycaster.h"

#include <cstdint>

namespace Dungeon::Icon
{

/// Draws `texture` with its top left at (x, y) into the rows [firstRow,
/// firstRow + rowCount) of a target whose row `firstRow` starts at `dst`,
/// `stride` pixels a row, only in columns [clipLeft, clipRight). Its
/// transparent pixels are left as they were.
void Draw(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight, int x, int y,
          const Texture& texture);

}
