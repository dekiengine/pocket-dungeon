#include "crawler/GlowingTextures.h"

#include "common/Hot.h"
#include "crawler/Looks.h"

#include <deki/LogSystem.h>

#include <algorithm>

namespace Dungeon
{

namespace
{

// Which way a colour glows, judged on the brightest palette: fiery ones (red
// well over blue) and watery ones (bright blue-green).
uint8_t GlowOf(uint16_t colour)
{
    const int r = (colour >> 11) * 255 / 31;
    const int g = ((colour >> 5) & 63) * 255 / 63;
    const int b = (colour & 31) * 255 / 31;
    if (colour == kTransparent)
    {
        return 0;
    }
    if (r > 170 && r > g && b < 110)
    {
        return 1;
    }
    if (b > 140 && g > 120 && r < 140)
    {
        return 2;
    }
    return 0;
}

// `colour` brightened or dimmed to `scale` 256ths of itself, each channel
// stopping at its brightest.
uint16_t Scaled(uint16_t colour, int scale)
{
    const int r = std::min(((colour >> 11) * scale) >> 8, 31);
    const int g = std::min((((colour >> 5) & 63) * scale) >> 8, 63);
    const int b = std::min(((colour & 31) * scale) >> 8, 31);
    return static_cast<uint16_t>((r << 11) | (g << 5) | b);
}

}

bool GlowingTextures::Allocate()
{
    m_Count = 0;
    const std::span<const Texture* const> glowing = Looks::GlowingTextures();
    size_t entries = 0;
    for (const Texture* source : glowing)
    {
        entries += source->colours <= 32 ? static_cast<size_t>(source->levels * source->colours) : 0;
    }
    if (!m_Glowing.Allocate(glowing.size(), Deki::Memory::Internal) ||
        !m_Palettes.Allocate(entries, Deki::Memory::Internal))
    {
        DEKI_LOG_WARNING("Crawler: no room for the glowing palettes; nothing glows");
        return false;
    }
    uint16_t* next = m_Palettes.Data();
    for (const Texture* source : glowing)
    {
        const int count = source->levels * source->colours;
        if (m_Count >= kMaxGlowing || source->colours > 32)
        {
            continue;
        }
        Glowing& g = m_Glowing[m_Count++];
        g.source = source;
        g.live = *source;
        g.palette = next;
        g.live.palette = next;
        next += count;
        std::copy_n(source->palette, count, g.palette);
        for (int i = 0; i < source->colours; ++i)
        {
            g.hot[i] = GlowOf(source->palette[i]);
        }
    }
    return true;
}

DUNGEON_HOT void GlowingTextures::Animate(uint32_t timeMs, int zone)
{
    for (int k = 0; k < m_Count; ++k)
    {
        Glowing& g = m_Glowing[k];
        const Texture& source = *g.source;
        if (Looks::IsOtherZonesEcho(g.source, zone))
        {
            continue;
        }
        for (int i = 0; i < source.colours; ++i)
        {
            if (g.hot[i] == 0)
            {
                continue;
            }
            const int speed = g.hot[i] == 1 ? 2 : 3;
            const Fix wave = Raycaster::Sin(static_cast<int>(timeMs / speed) + i * 97 + k * 31);
            // 0.65 to 1.35 of the colour, in 1/256ths.
            const int scale = 256 + static_cast<int>((static_cast<int64_t>(wave) * 90) >> kFixShift);
            for (int level = 0; level < source.levels; ++level)
            {
                const int at = level * source.colours + i;
                const uint16_t value = Scaled(source.palette[at], scale);
                // Never the transparent colour by chance.
                g.palette[at] = value == kTransparent ? value ^ 1 : value;
            }
        }
    }
}

const Texture* GlowingTextures::Live(const Texture* texture) const
{
    for (int i = 0; i < m_Count; ++i)
    {
        if (m_Glowing[i].source == texture)
        {
            return &m_Glowing[i].live;
        }
    }
    return texture;
}

}
