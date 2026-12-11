#pragma once

// Textures whose glowing colours pulse (lava, water, crystals, flames): a copy
// of each one's palettes in RAM, changed every frame. Everything else draws
// straight from flash.

#include "render/Raycaster.h"

#include <deki/providers/Buffer.h>

#include <array>
#include <cstdint>

namespace Dungeon
{

class GlowingTextures
{
public:
    /// Takes the RAM for the copies, in internal RAM (read for every pixel of a
    /// glowing surface). False when there was none: then nothing glows, and
    /// everything still shows in its own colours.
    bool Allocate();

    /// Each glowing colour brightens and dims on its own wave: lava flows,
    /// water shimmers, flames flicker. Echo stones only the zone's own.
    void Animate(uint32_t timeMs, int zone);

    /// The glowing copy of `texture`, or `texture` itself when it has none.
    const Texture* Live(const Texture* texture) const;

    /// True when `Live(texture)` is a copy in RAM, whose palettes change.
    bool IsLive(const Texture* texture) const { return Live(texture) != texture; }

private:
    struct Glowing
    {
        const Texture* source = nullptr;
        Texture live;
        // Every shade of its colours, in m_Palettes.
        uint16_t* palette = nullptr;
        // Which colours glow: 1 lava or fire, 2 water or crystal, 0 none.
        std::array<uint8_t, 32> hot{};
    };
    static constexpr int kMaxGlowing = 24;

    // Allocated, not inline: the engine addresses a component's fields with
    // 16-bit offsets, so the component that holds this stays under 64 KB.
    Deki::Buffer<Glowing> m_Glowing;
    // Their palettes, one after another: each as long as its texture's own (a
    // sprite's a few hundred bytes, a wall's a kilobyte).
    Deki::Buffer<uint16_t> m_Palettes;
    int m_Count = 0;
};

}
