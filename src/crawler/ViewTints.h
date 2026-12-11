#pragma once

// Colour washed over the whole 3D view: a spell's flash, and the disco's
// sliding bands of colour.

#include <cstdint>

namespace Dungeon::ViewTints
{

/// Tints view rows [firstRow, firstRow + rowCount) toward `colour`, by
/// `amount` 256ths, in columns [clipLeft, min(clipRight, width)). `dst` is the
/// first of those rows, one every `stride` pixels.
void Flash(uint16_t* dst, int stride, int rowCount, int clipLeft, int clipRight, int width, uint16_t colour,
           int amount);

/// The disco: every 24 rows a colour of its own, the bands sliding down as
/// `timeMs` goes on.
void Disco(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight, int width,
           uint32_t timeMs);

}
