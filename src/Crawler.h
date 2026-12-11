#pragma once

// The first-person crawler in the scene: turns keys into moves, runs the game
// (CrawlerGame), and draws the 3D view and the HUD's bar and minimap through
// its own render pass, strip by strip, straight into the frame: the words
// too, in its own fonts. The scene holds only this and its camera.
//
// It brings the pieces in crawler/ together: the 3D view (WorldView), the
// cards over it (Cards), the message box (Toast), the keys (KeyBindings), the
// save (SaveStore) and the speakers (SoundOutput).

#include "crawler/Cards.h"
#include "crawler/FrameStats.h"
#include "crawler/KeyBindings.h"
#include "crawler/ScaledScreen.h"
#include "crawler/SoundOutput.h"
#include "crawler/Toast.h"
#include "crawler/WorldView.h"
#include "game/CrawlerGame.h"
#include "screen/MenuPanel.h"
#include "screen/ViewEffects.h"
#include "sound/Chip.h"
#include "sound/SoundCues.h"

#include <deki/Engine.h>
#include <deki/ISortableProvider.h>
#include <deki/providers/Buffer.h>
#include <deki/reflection/ObjectRef.h>

#include "CameraComponent.h"

#include <cstddef>
#include <cstdint>

namespace DekiRendering
{
struct RenderContext;
class DirtyRegion;
}

DEKI_CATEGORY("Game")
DEKI_DESCRIPTION("A first-person dungeon crawler: the 3D view, the minimap and the HP bar, drawn by its render pass.")
class Crawler : public Deki::Component, public Deki::ISortableProvider
{
public:
    DEKI_EXPORT
    DEKI_TOOLTIP("The camera that shows the game. In the editor's Scene View the dungeon is drawn inside its frame.")
    Deki::ObjectRef<DekiRendering::CameraComponent> gameCamera;

    DEKI_EXPORT
    DEKI_TOOLTIP("Rows of the screen the 3D view takes, from the top. The rest is the HUD.")
    int32_t viewHeight = 240;

    DEKI_EXPORT
    DEKI_TOOLTIP("How far the hero's torch lights, in tenths of a tile.")
    int32_t lightReach = 55;

    ~Crawler() override;

    // The 2D renderer only visits objects it can sort; drawn first, under the
    // HUD's words.
    int32_t GetSortingOrder() const override { return -1000; }
    void Start() override;
    void Update() override;

    /// Draws the 3D view and the HUD graphics into the rows of `ctx`, inside
    /// its redraw rectangle. Called by the pass for each part of the frame.
    void Draw(DekiRendering::RenderContext& ctx);
    /// True when `ctx`'s frame is the game's own screen, pixel for pixel.
    bool IsNativeScreen(const DekiRendering::RenderContext& ctx);

    /// Where this frame differs from the last, for redrawing only that: the
    /// 3D view when the view moved, the HUD panel when what it shows changed.
    /// Where the screen is scaled into `ctx`'s frame (the editor's Play view),
    /// the whole frame when anything changed.
    void AddChanges(const DekiRendering::RenderContext& ctx, DekiRendering::DirtyRegion& changed);

private:
    // Starting up and saving.
    void Setup();
    void Load();
    void Save();
    void ShowTitle(bool shown);
    void LeaveTitle();

    // Keys.
    void OnKey(uint32_t key);
    /// A key in the keys menu: true when it was for the menu's own lines.
    bool KeysMenuKey(uint32_t key);
    Dungeon::Action MenuAction(uint32_t key, bool takes) const;
    Dungeon::Action PlayAction(uint32_t key) const;

    // Each frame.
    void ActQueued();
    void PlaySounds(int ms);
    void PrepareView(int ms);
    /// Notes whether the view or the HUD show something new this frame.
    void TrackChanges();
    /// True while a card of its own is up: someone speaking.
    bool CardUp() const;
    /// True while the message box shows.
    bool ToastShown() const;

    // Drawing.
    bool GameScreenRect(const DekiRendering::RenderContext& ctx, Dungeon::ScaledScreen::Placement& placed);
    void DrawScaled(DekiRendering::RenderContext& ctx, int clipLeft, int clipRight, int top, int bottom, bool wide);
    void DrawScreen(uint16_t* rowsAt0, int strideBytes, int top, int bottom, int clipLeft, int clipRight);
    void DrawOverlays(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight) const;

    static void FillSound(void* context, int16_t* out, int frames);

    Dungeon::CrawlerGame m_Game;
    Dungeon::WorldView m_World;
    Dungeon::ViewEffects m_Effects;
    Dungeon::MenuPanel m_Panel;
    // What the hero faces, for the prompt.
    Dungeon::Target m_Target;
    Dungeon::Cards m_Cards;
    Dungeon::Toast m_Toast;
    Dungeon::KeyBindings m_Keys;
    Dungeon::FrameStats m_Stats;

    // The sounds: a chip of three voices, asked for them as the game changes,
    // and pulled for samples by the board's speakers (from an interrupt on the
    // PicoCalc; from SDL's audio thread on a computer). The speakers come
    // after the chip, so they stop before it goes.
    Dungeon::Chip::Player m_Chip;
    Dungeon::SoundCues m_Cues;
    Dungeon::SoundOutput m_Speakers;
    int m_SavedVolume = -1;

    // What the save keeps, as last saved.
    int m_Deepest = 1;
    int m_PagesKnown = 0;
    Dungeon::Legend m_Legend;
    uint32_t m_SavedLegend = 0;

    size_t m_Listener = 0;
    // One move waits while the last still glides, so quick presses chain.
    Dungeon::Action m_Queued = Dungeon::Action::None;
    uint32_t m_TimeMs = 0;
    bool m_OnTitle = true;
    int m_TitleAngle = 0;
    bool m_Ready = false;

    // What the view and the HUD showed last, and whether that changed since
    // the last frame was sent.
    uint32_t m_ViewSignature = 0;
    uint32_t m_HudSignature = 0;
    bool m_ViewChanged = true;
    bool m_HudChanged = true;

    // The whole game screen, for drawing it scaled into a frame that is not
    // the game's own (the editor's Scene View). Never allocated on a board.
    Deki::Buffer<uint16_t> m_Preview;
};
