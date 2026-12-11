#pragma once

// The 3D view of the world: the raycaster and its memory, the textures it
// reads (the place's own copied into RAM, the glowing ones pulsing), and
// getting it ready each frame for where the hero stands, what is around and
// how the torch flickers.

#include "common/Signature.h"
#include "crawler/FrameStats.h"
#include "crawler/GlowingTextures.h"
#include "game/CrawlerGame.h"
#include "render/Raycaster.h"
#include "render/TextureCache.h"
#include "screen/ViewEffects.h"
#include "world/Village.h"

#include <deki/providers/Buffer.h>

#include <array>
#include <cstdint>

namespace Dungeon
{

class WorldView
{
public:
    /// What the view is asked to show this frame, beside the game.
    struct Moment
    {
        uint32_t timeMs = 0;
        bool onTitle = false;
        /// Turned this much further (the title's slow spin).
        int turn = 0;
        /// How far the hero's torch lights, in tenths of a tile.
        int32_t lightReach = 55;
    };

    /// Sizes the view `width` by `height` screen pixels and takes its memory.
    /// Logs what it could not have.
    void Setup(int width, int height);

    /// Gets the view ready for `game` as it is now. The time the rays took goes
    /// to `stats`.
    void Prepare(const CrawlerGame& game, ViewEffects& effects, FrameStats& stats, const Moment& moment);

    /// Adds where the view looks from and what it holds to `view`, for telling
    /// whether it changed: first the eye and the hand, then the things in sight.
    void SignEye(Signature& view) const;
    void SignThings(Signature& view) const;

    Raycaster& Ray() { return m_Ray; }
    const Raycaster& Ray() const { return m_Ray; }
    /// The things' textures, the glowing ones live.
    const CrawlerTextures& Textures() const { return m_Textures; }

private:
    // The place's walls, floors and ceiling copied into RAM (TextureCache.h).
    static constexpr size_t kTextureRam = 32 * 1024;
    static constexpr int kCells = kMapWidth * kMapHeight;
    static constexpr int kVillageFronts = Village::kBuildings + 1;
    // Which look the RAM holds textures for: a zone, the village or indoors.
    static constexpr int kVillageLook = -1;
    static constexpr int kInteriorLook = -2;
    static constexpr int kNoLook = -3;

    /// Takes the view's storage, the textures' RAM and the glowing palettes.
    /// False when the first two were not all had.
    bool TakeMemory(size_t rayBytes);
    /// The billboards' textures, with the glowing ones swapped in.
    void LiveTextures();
    /// A texture as the view should read it: its glowing copy when it has one,
    /// its pixels in RAM when there is room.
    const Texture* InRam(const Texture* texture);
    void ShowVillage(const CrawlerGame& game);
    void PlaceLights(const CrawlerGame& game, uint32_t timeMs);
    Overlay Hand(const CrawlerGame& game, uint32_t timeMs, int bob) const;

    Raycaster m_Ray;
    // Allocated, not inline: the engine addresses a component's fields with
    // 16-bit offsets, so a component stays under 64 KB.
    Deki::Buffer<uint64_t> m_RayStorage;
    Deki::Buffer<uint8_t> m_TextureRam;
    TextureCache m_TextureCache;
    int m_CachedLook = kNoLook;
    GlowingTextures m_Glowing;
    CrawlerTextures m_Textures;

    std::array<Billboard, Raycaster::kMaxBillboards> m_Billboards{};
    int m_BillboardCount = 0;
    std::array<Raycaster::Shadow, Raycaster::kMaxShadows> m_Shadows{};

    // The village: which building front each wall tile shows, the fronts as
    // the view reads them, the tiles in the houses' shadow, and whether the
    // sky is up.
    std::array<uint8_t, kCells> m_VillageCells{};
    std::array<const Texture*, kVillageFronts> m_VillageFronts{};
    std::array<uint8_t, kCells> m_Gloom{};
    bool m_Sky = false;

    // Where the view looked from last, and how.
    Fix m_X = 0;
    Fix m_Y = 0;
    int m_Angle = 0;
    Fix m_Reach = 0;
    int m_Bob = 0;
    Overlay m_Hand;
};

}
