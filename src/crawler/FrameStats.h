#pragma once

// The frame rate in the log every two seconds, for measuring on a board, and
// where a frame's time went: getting the view ready (the rays alone in
// brackets), drawing the view (its walls, floors and sprites), its overlays
// and menu, and the HUD. The rest is the engine and the screen.

#include "render/Raycaster.h"

#include <cstdint>

namespace Dungeon
{

class FrameStats
{
public:
    /// Counts a frame at `nowUs`, and every two seconds logs what was counted
    /// since the last line. `place` says where the hero is (a floor's depth,
    /// -1 the village, -2 a building, -3 the title), so a slow place shows
    /// itself.
    void CountFrame(uint64_t nowUs, Raycaster& ray, int place);

    void AddPrepare(uint64_t us) { m_PrepareUs += us; }
    void AddRays(uint64_t us) { m_RaysUs += us; }
    void AddView(uint64_t us) { m_ViewUs += us; }
    void AddOverlays(uint64_t us) { m_OverlaysUs += us; }
    void AddHud(uint64_t us) { m_HudUs += us; }

private:
    static constexpr uint64_t kWindowUs = 2000000;

    uint64_t m_WindowStartUs = 0;
    uint32_t m_Frames = 0;
    // Microseconds since the last log line.
    uint64_t m_PrepareUs = 0;
    uint64_t m_RaysUs = 0;
    uint64_t m_ViewUs = 0;
    uint64_t m_OverlaysUs = 0;
    uint64_t m_HudUs = 0;
};

}
