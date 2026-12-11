#pragma once

// The title's logo: the game's name in big outlined letters, cream to deep
// orange, in the middle of the view.

#include <cstdint>

namespace Dungeon::TitleLogo
{

/// Draws the logo over view rows [firstRow, firstRow + rowCount) of a view
/// `width` wide, into `dst` (the first of those rows, one every `stride`
/// pixels), only in columns [clipLeft, clipRight).
void Draw(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight, int width);

}
