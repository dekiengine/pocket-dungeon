#pragma once

// The HUD below the 3D view: HP and MP bars, attack, defence and gold, the
// level (at home: the materials in the store), the depth and the zone's name,
// the heart shards, and the minimap on its own card.

#include "game/CrawlerGame.h"
#include "screen/ViewEffects.h"

#include <cstdint>

namespace Dungeon::Hud
{

/// Draws HUD rows [firstRow, firstRow + rowCount) of a HUD `width` by
/// `height` pixels into `dst` (the first of those rows, one every
/// `strideBytes`), only in columns [clipLeft, clipRight).
void Draw(uint16_t* dst, int strideBytes, int firstRow, int rowCount, int clipLeft, int clipRight,
          const CrawlerGame& game, const ViewEffects& effects, int width, int height);

}
