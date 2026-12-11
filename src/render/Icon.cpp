#include "render/Icon.h"

namespace Dungeon::Icon
{

void Draw(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight, int x, int y,
          const Texture& texture)
{
    for (int i = 0; i < rowCount; ++i)
    {
        const int v = firstRow + i - y;
        if (v < 0 || v >= texture.size)
        {
            continue;
        }
        uint16_t* out = dst + i * stride;
        const uint8_t* texRow = texture.index + v * texture.size;
        for (int u = 0; u < texture.size; ++u)
        {
            const int px = x + u;
            const uint16_t colour = texture.palette[texRow[u]];
            if (px >= clipLeft && px < clipRight && colour != kTransparent)
            {
                out[px] = colour;
            }
        }
    }
}

}
