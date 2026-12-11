#pragma once

// The look of what the Crawler draws over the view and below it: flat dark
// panels, one warm accent, clean text. RGB565.

#include "render/SmoothText.h"

#include <cstdint>

namespace Dungeon::HudStyle
{

using SmoothText::Rgb;

constexpr uint16_t kPanelTop = Rgb(14, 16, 22);
constexpr uint16_t kPanelBottom = Rgb(22, 25, 33);
constexpr uint16_t kDivider = Rgb(42, 47, 60);
constexpr uint16_t kTrack = Rgb(38, 43, 54);
constexpr uint16_t kText = Rgb(232, 234, 240);
constexpr uint16_t kDim = Rgb(139, 147, 161);
// Amber.
constexpr uint16_t kAccent = Rgb(245, 182, 66);
// Rose.
constexpr uint16_t kHp = Rgb(244, 63, 94);
constexpr uint16_t kHpLight = Rgb(251, 113, 133);
constexpr uint16_t kHpLow = Rgb(190, 40, 60);
constexpr uint16_t kMp = Rgb(80, 140, 255);
constexpr uint16_t kMpLight = Rgb(140, 185, 255);
constexpr uint16_t kCardTint = Rgb(20, 24, 34);
constexpr uint16_t kCardBorder = Rgb(58, 66, 84);
constexpr uint16_t kMapPanel = Rgb(10, 12, 17);

}
