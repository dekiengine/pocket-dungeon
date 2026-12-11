#pragma once

// The prompt at the top of the view for what the hero faces: a foe's name
// over its health; a building's name, what raising it gives and what it costs
// beside what the village has; a thing's name, the key and what it does, and a
// line about it. And "TIPSY" on the left while a beer's courage lasts.

#include "game/GameObjects.h"

#include <cstdint>

namespace Dungeon::TargetPrompt
{

/// Draws the prompt for `target` over view rows [firstRow, firstRow +
/// rowCount) of a view `width` wide, into `dst` (the first of those rows, one
/// every `stride` pixels), only in columns [clipLeft, clipRight).
void Draw(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight, const Target& target,
          bool tipsy, int width);

}
