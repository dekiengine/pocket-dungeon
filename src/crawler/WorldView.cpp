#include "crawler/WorldView.h"

#include "crawler/Looks.h"
#include "render/SmoothText.h"

#include <deki/LogSystem.h>
#include <deki/Time.h>
#include <deki/providers/Memory.h>

#include <algorithm>

namespace Dungeon
{

namespace
{

// The view's pixels are this many screen pixels each way: chunky, while the
// text and the HUD over it stay sharp.
constexpr int kPixelSize = 2;
// The floor's shade far off and close by, the same everywhere.
constexpr uint16_t kFloorFar = 0x0000;
constexpr uint16_t kFloorNear = 0x4208;

// `value` times `wave` (a Fix from -1 to 1), in whole units.
int Swing(Fix wave, int value)
{
    return static_cast<int>((static_cast<int64_t>(wave) * value) >> kFixShift);
}

}

void WorldView::Setup(int width, int height)
{
    m_Ray.SetPixelSize(kPixelSize);
    m_Ray.SetSize(width, height);
    // Only what a view of this size needs: RAM left free is what lets the
    // screen be sent while the next frame is drawn.
    const size_t rayBytes = Raycaster::StorageBytes(width, height, kPixelSize);
    // The display sends a frame while the next is drawn only if, at the first
    // frame, it finds room for two copies of a strip of rows: two blocks of
    // 25.6 KB on this screen (40 rows of 320). Taken now, the game's own memory
    // leaves what is free in pieces too small for them (and every frame is
    // then sent while the game waits: 18 fps for 30). So their room is held
    // while the game takes its own, and let go after: it stays free, in one
    // piece. If the game's own does not fit beside it, the game comes first.
    {
        // And a little over, for what is taken before then.
        constexpr size_t kStripRoom = 320 * 40 * 2 + 2560;
        std::array<Deki::Buffer<uint8_t>, 2> room;
        const bool held = room[0].Allocate(kStripRoom, Deki::Memory::Internal) &&
                          room[1].Allocate(kStripRoom, Deki::Memory::Internal);
        const bool taken = TakeMemory(rayBytes);
        room[0].Reset();
        room[1].Reset();
        if (!taken)
        {
            TakeMemory(rayBytes);
        }
        if (!held || !taken)
        {
            DEKI_LOG_WARNING("Crawler: no room to keep the screen's strip copies in one piece; frames may be sent "
                             "while the game waits");
        }
    }
    if (m_RayStorage.Data())
    {
        m_Ray.SetStorage(m_RayStorage.Data(), rayBytes);
    }
    else
    {
        DEKI_LOG_ERROR("Crawler: no memory for the 3D view (%u bytes); it stays black",
                       static_cast<unsigned>(rayBytes));
    }
    m_Ray.SetClock([]() -> uint64_t { return Deki::Time::GetTimeUs(); });
    // The first zone's look until a frame says otherwise.
    const Looks::PlaceLook& first = Looks::ZoneLook(0);
    m_Ray.SetWallTextures(first.walls[0], nullptr);
    m_Ray.SetHideoutWalls(first.cracked, &Looks::Door());
    m_Ray.SetFloorTextures(first.floors[0], first.ceiling);
    if (m_TextureRam.Data())
    {
        m_TextureCache.SetStorage(m_TextureRam.Data(), kTextureRam);
    }
}

bool WorldView::TakeMemory(size_t rayBytes)
{
    const bool ray = m_RayStorage.Allocate((rayBytes + 7) / 8, Deki::Memory::Internal);
    const bool textures = m_TextureRam.Allocate(kTextureRam, Deki::Memory::Internal);
    // Without room, nothing glows; everything still shows, in its own colours.
    m_Glowing.Allocate();
    LiveTextures();
    return ray && textures;
}

void WorldView::LiveTextures()
{
    m_Textures = Looks::BillboardTextures();
    for (const Texture*& t : m_Textures.props)
    {
        t = m_Glowing.Live(t);
    }
    for (const Texture*& t : m_Textures.torch)
    {
        t = m_Glowing.Live(t);
    }
    for (const Texture*& t : m_Textures.torchViews)
    {
        t = m_Glowing.Live(t);
    }
}

const Texture* WorldView::InRam(const Texture* texture)
{
    const Texture* live = m_Glowing.Live(texture);
    return m_TextureCache.Hold(live, live != texture);
}

void WorldView::Prepare(const CrawlerGame& game, ViewEffects& effects, FrameStats& stats, const Moment& moment)
{
    // The place's look. Inside a building is indoors: no sky.
    const bool inside = game.GetInside() >= 0;
    const bool village = game.IsInVillage() && !inside;
    const int zone = game.GetZone();
    const Looks::PlaceLook& look = inside    ? Looks::InteriorLook()
                                   : village ? Looks::VillageLook()
                                             : Looks::ZoneLook(zone);
    const int lookKey = inside ? kInteriorLook : village ? kVillageLook : zone;
    if (lookKey != m_CachedLook)
    {
        // Somewhere else: its textures into RAM, the most read first.
        m_CachedLook = lookKey;
        m_TextureCache.Clear();
    }
    if (village)
    {
        ShowVillage(game);
    }
    else
    {
        m_Ray.SetCellWalls(nullptr, nullptr, 0);
        m_Ray.SetWallTops(nullptr, 0, nullptr);
        m_Ray.SetSky(nullptr);
        m_Ray.SetGloom(nullptr);
    }
    if (village != m_Sky)
    {
        // Dusk over the village: warm at the horizon, deep blue overhead.
        m_Sky = village;
        if (village)
        {
            m_Ray.SetFloorColours(SmoothText::Rgb(206, 122, 98), SmoothText::Rgb(24, 26, 62), kFloorFar, kFloorNear);
        }
        else
        {
            m_Ray.SetFloorColours(0x0000, 0x2104, kFloorFar, kFloorNear);
        }
    }
    m_Glowing.Animate(moment.timeMs, zone);

    // Into RAM in the order they are read most: the walls, the floor and
    // ceiling, the floor's marks, then the rarer walls.
    std::array<const Texture*, Raycaster::kMaxWallKinds> walls{};
    for (int i = 0; i < look.wallCount; ++i)
    {
        walls[i] = InRam(look.walls[i]);
    }
    const std::array<const Texture*, Raycaster::kMaxFloorKinds> floors{ InRam(look.floors[0]), InRam(look.floors[1]) };
    const Texture* ceiling = InRam(look.ceiling);
    m_Ray.SetFloorLook(FloorLook::StairsHole, InRam(&Looks::StairsHole()));
    m_Ray.SetFloorLook(FloorLook::Spikes, InRam(&Looks::Spikes()));
    m_Ray.SetFloorLook(FloorLook::Rune, InRam(&Looks::Rune()));
    if (village)
    {
        m_Ray.SetSky(InRam(&Looks::Sky()));
        const auto fronts = Looks::VillageFronts();
        for (int b = 0; b < kVillageFronts; ++b)
        {
            m_VillageFronts[b] = InRam(fronts[b]);
        }
        m_Ray.SetCanopy(InRam(&Looks::Canopy()));
    }
    else
    {
        m_Ray.SetCanopy(nullptr);
    }
    m_Ray.SetWalls(walls.data(), look.wallCount);
    // The cracked wall as broken as its blows have left it.
    const int blows = game.GetWallBlows();
    const Texture* cracked = village || inside || blows == 0 ? look.cracked : Looks::BrokenWall(zone, blows);
    m_Ray.SetHideoutWalls(InRam(cracked), InRam(&Looks::Door()), look.echo ? InRam(look.echo) : nullptr);
    m_Textures.rubble = look.walls[0];
    m_Ray.SetFloors(floors.data(), Raycaster::kMaxFloorKinds, ceiling);
    m_Ray.SetReflectiveFloor(zone == 2);
    m_Ray.SetTime(moment.timeMs);
    PlaceLights(game, moment.timeMs);

    // The torch flickers: its reach wavers a little, two slow waves mixed.
    // Out in the sun it reaches across the village; indoors, with the torches
    // and the windows, less; down below, a little less than the torch would
    // like.
    const Fix reach = village  ? (moment.lightReach * kFixOne) / 10 * 4
                      : inside ? (moment.lightReach * kFixOne) / 100 * 13
                               : (moment.lightReach * kFixOne) / 100 * 8;
    const Fix flicker = (Raycaster::Sin(static_cast<int>(moment.timeMs / 4)) +
                         Raycaster::Sin(static_cast<int>(moment.timeMs * 5 / 11))) /
                        40;
    m_Reach = reach + flicker;
    m_Ray.SetLightReach(m_Reach);

    // A step bobs the view: down and back up once. A blow or a hurt jolts it
    // up and down, less and less.
    m_Bob = game.IsStepping() ? Swing(Raycaster::Sin(game.GlideProgress() / 2), 4) : 0;
    m_Bob += moment.onTitle ? 0 : effects.Kick();
    m_Ray.SetHorizonOffset(m_Bob);

    game.GetView(m_X, m_Y, m_Angle);
    if (!moment.onTitle && game.GetTipsy() > 0)
    {
        // Tipsy: the view sways, less as it wears off.
        m_Angle += Swing(Raycaster::Sin(static_cast<int>(moment.timeMs / 4)), std::min(game.GetTipsy(), 10));
    }
    if (moment.onTitle)
    {
        m_Angle += moment.turn;
    }

    m_Hand = moment.onTitle || game.IsDead() ? Overlay{} : Hand(game, moment.timeMs, m_Bob);
    m_Ray.SetOverlay(m_Hand);
    // Nothing kept from the last frame (a flash's palette).
    m_Billboards.fill(Billboard{});
    m_BillboardCount = game.GetBillboards(m_Textures, m_Billboards.data(), Raycaster::kMaxBillboards);
    m_BillboardCount = effects.AddBillboards(m_Billboards.data(), m_BillboardCount, Raycaster::kMaxBillboards);
    const int shadows = game.GetShadows(m_Shadows.data(), Raycaster::kMaxShadows);
    m_Ray.SetShadows(m_Shadows.data(), shadows);
    const uint64_t raysFrom = Deki::Time::GetTimeUs();
    m_Ray.Prepare(game.GetMap(), m_X, m_Y, m_Angle, m_Billboards.data(), m_BillboardCount);
    stats.AddRays(Deki::Time::GetTimeUs() - raysFrom);
    effects.Place(m_Ray);
}

void WorldView::ShowVillage(const CrawlerGame& game)
{
    // Each building's tile shows its front once raised, the ruin before.
    for (int b = 0; b < Village::kBuildings; ++b)
    {
        const Cell c = Village::BuildingCell(b);
        m_VillageCells[c.y * kMapWidth + c.x] =
            static_cast<uint8_t>(game.GetLegend().buildings[b] > 0 ? b + 1 : Village::kBuildings + 1);
    }
    std::ranges::copy(Looks::VillageFronts(), m_VillageFronts.begin());
    m_Ray.SetCellWalls(m_VillageCells.data(), m_VillageFronts.data(), kVillageFronts);
    m_Ray.SetWallTops(Looks::VillageTops().data(), static_cast<int>(Looks::VillageTops().size()),
                      Looks::VillageFrontTops().data());
    m_Ray.SetSky(&Looks::Sky());
    // The alley between the houses, in their shadow.
    for (int y = 0; y < kMapHeight; ++y)
    {
        for (int x = 0; x < kMapWidth; ++x)
        {
            m_Gloom[y * kMapWidth + x] = static_cast<uint8_t>(Village::Gloom({ x, y }));
        }
    }
    m_Ray.SetGloom(m_Gloom.data());
}

void WorldView::PlaceLights(const CrawlerGame& game, uint32_t timeMs)
{
    // The torches light the walls round them.
    std::array<Fix, CrawlerGame::kMaxTorches> lightX{};
    std::array<Fix, CrawlerGame::kMaxTorches> lightY{};
    int lights = 0;
    for (int i = 0; i < CrawlerGame::kMaxTorches; ++i)
    {
        const Torch& t = game.GetTorch(i);
        if (t.present)
        {
            lightX[lights] = t.x;
            lightY[lights] = t.y;
            ++lights;
        }
    }
    // Each torch's pool of light breathes: two waves, so it never repeats
    // plainly.
    const Fix radius = kFixOne * 5 / 2 + Raycaster::Sin(static_cast<int>(timeMs / 3)) / 6 +
                       Raycaster::Sin(static_cast<int>(timeMs * 7 / 5)) / 14;
    m_Ray.SetLights(lightX.data(), lightY.data(), lights, radius);
}

Overlay WorldView::Hand(const CrawlerGame& game, uint32_t timeMs, int bob) const
{
    // The weapon in hand, bottom right: it rises and falls with each breath
    // (about 2.4 s a breath) and drifts a little, swings with a step and
    // thrusts forward on an attack.
    constexpr int kTextureSize = 64;
    constexpr int kScale = 2;
    const int time = static_cast<int>(timeMs);
    const Fix breath = Raycaster::Sin(time * 3 / 7);
    const Fix drift = Raycaster::Sin(time * 3 / 14 + kAngleSteps / 4);
    const Fix stride = game.IsStepping() ? Raycaster::Sin(game.GlideProgress() / 2) : 0;
    Overlay hand;
    hand.texture = Looks::Hand(game.GetWeapon());
    hand.scale = kScale;
    hand.x = m_Ray.GetWidth() - kTextureSize * kScale + 4 + Swing(drift, 3) - Swing(stride, 6);
    hand.y = m_Ray.GetHeight() - kTextureSize * kScale + 36 + bob * 2 + Swing(breath, 4);
    const int swing = game.SwingProgress();
    if (swing >= 0)
    {
        // 0 -> 1 -> 0 over the blow.
        const Fix thrust = Raycaster::Sin(swing / 2);
        hand.x -= Swing(thrust, 56);
        hand.y -= Swing(thrust, 44);
    }
    return hand;
}

void WorldView::SignEye(Signature& view) const
{
    view.Add(m_X).Add(m_Y).Add(m_Angle);
    view.Add(m_Reach).Add(m_Bob);
    view.Add(m_Hand.x).Add(m_Hand.y).Add(m_Hand.texture != nullptr);
}

void WorldView::SignThings(Signature& view) const
{
    for (int i = 0; i < m_BillboardCount; ++i)
    {
        const Billboard& b = m_Billboards[i];
        view.Add(b.x).Add(b.y).Add(b.scale);
    }
}

}
