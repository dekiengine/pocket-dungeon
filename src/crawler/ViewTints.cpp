#include "crawler/ViewTints.h"

#include "common/Hot.h"
#include "render/SmoothText.h"

#include <algorithm>
#include <array>

namespace Dungeon::ViewTints
{

namespace
{

constexpr std::array<uint16_t, 6> kDisco{ SmoothText::Rgb(255, 60, 120), SmoothText::Rgb(255, 200, 40),
                                          SmoothText::Rgb(60, 230, 120), SmoothText::Rgb(40, 200, 255),
                                          SmoothText::Rgb(150, 90, 255), SmoothText::Rgb(255, 110, 40) };
constexpr int kDiscoBandRows = 24;
constexpr int kDiscoMsPerRow = 60;
constexpr int kDiscoAmount = 56;

}

DUNGEON_HOT void Flash(uint16_t* dst, int stride, int rowCount, int clipLeft, int clipRight, int width,
                       uint16_t colour, int amount)
{
    const int right = std::min(clipRight, width);
    for (int i = 0; i < rowCount; ++i)
    {
        uint16_t* out = dst + i * stride;
        for (int x = clipLeft; x < right; ++x)
        {
            out[x] = SmoothText::Mix(out[x], colour, amount);
        }
    }
}

DUNGEON_HOT void Disco(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight, int width,
                       uint32_t timeMs)
{
    const int shift = static_cast<int>(timeMs / kDiscoMsPerRow);
    const int right = std::min(clipRight, width);
    for (int i = 0; i < rowCount; ++i)
    {
        const uint16_t colour = kDisco[((firstRow + i + shift) / kDiscoBandRows) % static_cast<int>(kDisco.size())];
        uint16_t* out = dst + i * stride;
        for (int x = clipLeft; x < right; ++x)
        {
            out[x] = SmoothText::Mix(out[x], colour, kDiscoAmount);
        }
    }
}

}
