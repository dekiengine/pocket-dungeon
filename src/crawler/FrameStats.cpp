#include "crawler/FrameStats.h"

#include <deki/LogSystem.h>
#include <deki/providers/Memory.h>

namespace Dungeon
{

void FrameStats::CountFrame(uint64_t nowUs, Raycaster& ray, int place)
{
    if (m_WindowStartUs == 0)
    {
        m_WindowStartUs = nowUs;
    }
    ++m_Frames;
    if (nowUs - m_WindowStartUs < kWindowUs)
    {
        return;
    }
    const uint32_t fpsTenths = static_cast<uint32_t>(m_Frames * 10000000ull / (nowUs - m_WindowStartUs));
    // A frame's average, in tenths of a millisecond.
    const auto tenthsMs = [this](uint64_t us)
    { return static_cast<unsigned>(us / (m_Frames > 0 ? m_Frames : 1) / 100); };
    const unsigned prepare = tenthsMs(m_PrepareUs);
    const unsigned rays = tenthsMs(m_RaysUs);
    const unsigned view = tenthsMs(m_ViewUs);
    const unsigned overlays = tenthsMs(m_OverlaysUs);
    const unsigned hud = tenthsMs(m_HudUs);
    const unsigned walls = tenthsMs(ray.TakeStageUs(Raycaster::kWallsStage));
    const unsigned floors = tenthsMs(ray.TakeStageUs(Raycaster::kFloorsStage));
    const unsigned sprites = tenthsMs(ray.TakeStageUs(Raycaster::kSpritesStage));
    // And the RAM left free: too little, and the screen is sent while the
    // game waits.
    DEKI_LOG_INFO("Crawler: %u.%u fps at %d | ms per frame: prepare %u.%u (rays %u.%u), view %u.%u (walls %u.%u, "
                  "floors %u.%u, sprites %u.%u), overlays %u.%u, hud %u.%u | %u KB free",
                  static_cast<unsigned>(fpsTenths / 10), static_cast<unsigned>(fpsTenths % 10), place, prepare / 10,
                  prepare % 10, rays / 10, rays % 10, view / 10, view % 10, walls / 10, walls % 10, floors / 10,
                  floors % 10, sprites / 10, sprites % 10, overlays / 10, overlays % 10, hud / 10, hud % 10,
                  static_cast<unsigned>(Deki::Memory::GetAvailableInternal() / 1024));
    m_WindowStartUs = nowUs;
    m_Frames = 0;
    m_PrepareUs = 0;
    m_RaysUs = 0;
    m_ViewUs = 0;
    m_OverlaysUs = 0;
    m_HudUs = 0;
}

}
