#include "Crawler.h"

#include "common/Hot.h"
#include "common/Signature.h"
#include "crawler/Hud.h"
#include "crawler/Looks.h"
#include "crawler/SaveStore.h"
#include "crawler/TargetPrompt.h"
#include "crawler/TitleLogo.h"
#include "crawler/ViewTints.h"

#include "DekiInput.h"
#include "DekiRenderPassRegistry.h"
#include "DekiRenderer.h"
#include "DirtyRegion.h"
#include "Keys.h"
#include "QuadBlit.h"

#include <deki/ComponentInterfaceAdapters.h>
#include <deki/LogSystem.h>
#include <deki/Time.h>
#include <deki/providers/Memory.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <span>

using namespace Dungeon;

namespace
{

namespace Keys = DekiInput::Keys;

// The PicoCalc's screen: the 3D view on top, the HUD below it.
constexpr int kScreenWidth = 320;
constexpr int kScreenHeight = 320;
constexpr int kDefaultViewHeight = 240;
// Samples a second the chip is asked for.
constexpr int kSoundRate = 22050;
// How loud it starts. The PicoCalc has a volume wheel, which sets how loud it
// really is: the game stays high (not at the top) and leaves it to the wheel.
#if defined(DEKI_PICO)
constexpr int kFirstVolume = 75;
#else
constexpr int kFirstVolume = 50;
#endif
// The title's backdrop turns one step every this many ms.
constexpr int kTitleMsPerStep = 24;
// Keys the input gives codes this high or over are not on the keyboard.
constexpr uint32_t kFirstOtherKey = 1000;

// A thing's address, as a number for a frame's signature: what is named only
// changes when the name does.
int32_t AddressOf(const void* thing)
{
    return static_cast<int32_t>(reinterpret_cast<uintptr_t>(thing));
}

uint32_t NewSeed()
{
    return static_cast<uint32_t>(Deki::Time::GetTimeUs()) | 1u;
}

// Draws the 3D view and the HUD graphics of any object with a Crawler. Its one
// hook is Execute, so it draws strip by strip. Here, beside the Crawler, so the
// board's link (which leaves out files nothing calls into) keeps it.
class CrawlerPass : public DekiRendering::RenderPass
{
public:
    uint32_t HookMask() const override { return DekiRendering::RenderPassHooks::Execute; }
    bool WantsObject(Deki::Object* obj) const override { return obj->GetComponent<Crawler>() != nullptr; }
    // It writes pixels itself, and says so around them (BeforeWriting,
    // NoteWritten).
    bool WritesBuffer() const override { return false; }
    // Says where it changed, so a frame where only the view moved does not
    // send the HUD again, and a still frame sends nothing.
    bool ReportsChanges() const override { return true; }
    void AddChanges(Deki::Object* obj, const DekiRendering::RenderContext& ctx,
                    DekiRendering::DirtyRegion& changed) override
    {
        if (Crawler* crawler = obj->GetComponent<Crawler>())
        {
            crawler->AddChanges(ctx, changed);
        }
    }
    void Execute(Deki::Object* obj, DekiRendering::RenderContext& ctx) override
    {
        if (Crawler* crawler = obj->GetComponent<Crawler>())
        {
            crawler->Draw(ctx);
        }
    }
    const char* Name() const override { return "Crawler"; }
};

// Registered with autoAttach, so the scene needs no render pipeline change.
struct CrawlerPassRegistrar
{
    CrawlerPassRegistrar()
    {
        DekiRendering::RenderPassInfo info;
        info.factory = []() -> DekiRendering::RenderPass* { return new CrawlerPass(); };
        info.autoAttach = true;
        DekiRendering::DekiRenderPassRegistry::Register("crawler", info);
        // How the renderer finds Crawler's sorting order.
        Deki::ComponentInterfaceAdapters::Register(
            Deki::ISortableProvider::kInterfaceID, Deki::TypeId<Crawler>(), [](Deki::Component* c) -> void*
            { return static_cast<Deki::ISortableProvider*>(static_cast<Crawler*>(c)); });
    }
    ~CrawlerPassRegistrar() { DekiRendering::DekiRenderPassRegistry::Unregister("crawler"); }
};
CrawlerPassRegistrar s_CrawlerPassRegistrar;

}

Crawler::~Crawler()
{
    if (m_Listener != 0)
    {
        DekiInput::DekiInput::UnregisterEventCallback(m_Listener);
    }
}

void Crawler::FillSound(void* context, int16_t* out, int frames)
{
    static_cast<Crawler*>(context)->m_Chip.Render(out, frames, kSoundRate);
}

void Crawler::Setup()
{
    const int height = viewHeight > 0 && viewHeight <= kScreenHeight ? viewHeight : kDefaultViewHeight;
    m_World.Setup(kScreenWidth, height);
    m_Effects.SetDot(&Looks::Dust());
    m_Ready = true;
    DEKI_LOG_INFO("Crawler: %u bytes of RAM free after the game took its own",
                  static_cast<unsigned>(Deki::Memory::GetAvailableInternal()));
}

void Crawler::Start()
{
    Setup();
    m_Keys.Reset();
    m_Game.SetSoundVolume(kFirstVolume);
    Load();
    m_SavedVolume = m_Game.GetSoundVolume();
    m_Chip.SetVolume(m_SavedVolume);
    m_Speakers.Start(kSoundRate, &Crawler::FillSound, this);
    m_Game.SetDeepest(m_Deepest);
    m_Game.SetPagesKnown(m_PagesKnown);
    m_Game.SetLegend(m_Legend);
    m_SavedLegend = m_Game.GetLegendVersion();
    m_Game.GoHome(NewSeed());

    ShowTitle(true);
    m_Listener = DekiInput::DekiInput::RegisterEventCallback(
        [this](const DekiInput::InputEvent& e)
        {
            if (e.type == DekiInput::InputEventType::KeyDown)
            {
                OnKey(e.key);
            }
        });
}

void Crawler::Load()
{
    // What the save does not name stays as the game starts it.
    SaveFile::Data data;
    data.deepest = m_Deepest;
    data.pages = m_PagesKnown;
    data.legend = m_Legend;
    if (!SaveStore::Load(data))
    {
        return;
    }
    m_Deepest = data.deepest > 0 ? data.deepest : m_Deepest;
    m_PagesKnown = data.pages;
    m_Legend = data.legend;
    static_assert(KeyBindings::kCount == SaveFile::kKeys, "the save keeps every key that can be changed");
    m_Keys.Restore(data.keys);
    // How loud, when it says.
    if (data.volume >= 0)
    {
        m_Game.SetSoundVolume(data.volume);
    }
}

void Crawler::Save()
{
    SaveFile::Data data;
    data.deepest = m_Deepest;
    data.pages = m_PagesKnown;
    data.legend = m_Legend;
    std::ranges::copy(m_Keys.Keys(), data.keys);
    data.volume = m_Game.GetSoundVolume();
    SaveStore::Save(data);
}

void Crawler::ShowTitle(bool shown)
{
    m_OnTitle = shown;
    // Leaving the title, the first place shows its card.
    m_Cards.Reset();
    m_TitleAngle = 0;
    m_Effects.Reset(m_Game);
    m_Cues.Reset(m_Game);
    m_Toast.Clear();
    m_HudChanged = true;
    m_ViewChanged = true;
}

void Crawler::LeaveTitle()
{
    // The run starts fresh, with the controls shown the first time.
    ShowTitle(false);
    m_Game.GoHome(NewSeed());
    if (!m_Game.GetLegend().controlsShown)
    {
        m_Game.ShowControls();
    }
    m_Toast.ListenAfresh();
}

void Crawler::OnKey(uint32_t key)
{
    if (m_OnTitle)
    {
        // Any key leaves the title.
        LeaveTitle();
        return;
    }
    if (m_Cards.HidesView())
    {
        // Still dark: the new place is not shown yet.
        return;
    }
    if (m_Game.IsDead())
    {
        // Any key goes home, once the fall has had a moment.
        if (m_Cards.FallSkippable())
        {
            m_Queued = Action::Restart;
        }
        return;
    }
    const Menu menu = m_Game.GetMenu();
    if (menu == Menu::Echo)
    {
        if (m_Cards.EchoKey(m_Game))
        {
            m_Queued = Action::MenuClose;
        }
        return;
    }
    if (menu == Menu::Talk)
    {
        if (m_Cards.TalkKey(m_Game))
        {
            m_Queued = Action::MenuClose;
        }
        return;
    }
    const bool takes = key == Keys::Enter || m_Keys.Is(KeyBindings::Slot::Use, key);
    if (menu == Menu::Keys && (m_Keys.Waiting() >= 0 || takes) && KeysMenuKey(key))
    {
        return;
    }
    const Action action = menu != Menu::None ? MenuAction(key, takes) : PlayAction(key);
    if (action != Action::None)
    {
        m_Queued = action;
    }
}

bool Crawler::KeysMenuKey(uint32_t key)
{
    // Enter on a line waits for its new key; the key that comes is it (Esc
    // keeps the old one), and whichever line had that key takes the old one,
    // so no two share.
    if (m_Keys.Waiting() >= 0)
    {
        if (key != Keys::Esc && key != Keys::Enter && key < kFirstOtherKey)
        {
            m_Keys.Rebind(key);
            Save();
        }
        m_Keys.StopWaiting();
        return true;
    }
    // The line after the keys puts them all back.
    const int cursor = m_Game.GetMenuCursor();
    if (cursor < KeyBindings::kCount)
    {
        m_Keys.WaitFor(cursor);
        return true;
    }
    if (cursor == KeyBindings::kCount)
    {
        m_Keys.Reset();
        Save();
        return true;
    }
    return false;
}

Action Crawler::MenuAction(uint32_t key, bool takes) const
{
    // Up and down choose, Enter (or the use key) takes, Esc (or the menu key)
    // leaves.
    using Slot = KeyBindings::Slot;
    if (key == Keys::Up || m_Keys.Is(Slot::Forward, key))
    {
        return Action::MenuUp;
    }
    if (key == Keys::Down || m_Keys.Is(Slot::Back, key))
    {
        return Action::MenuDown;
    }
    if (takes || key == Keys::Right)
    {
        return Action::MenuSelect;
    }
    if (key == Keys::Esc || key == Keys::Backspace || key == Keys::Left || key == Keys::Tab ||
        m_Keys.Is(Slot::Menu, key))
    {
        return Action::MenuClose;
    }
    // A card to read closes with any key.
    const Menu menu = m_Game.GetMenu();
    if (menu == Menu::Page || menu == Menu::Book || menu == Menu::Controls || menu == Menu::Credits)
    {
        return Action::MenuClose;
    }
    return Action::None;
}

Action Crawler::PlayAction(uint32_t key) const
{
    // The keys that can be changed first, then the ones that always work.
    const Action bound = m_Keys.ActionFor(key);
    if (bound != Action::None)
    {
        return bound;
    }
    switch (key)
    {
        case Keys::Tab: return Action::OpenBag;
        case Keys::Up: return Action::Forward;
        case Keys::Down: return Action::Back;
        case Keys::Left: return Action::TurnLeft;
        case Keys::Right: return Action::TurnRight;
        case Keys::Enter: return Action::Interact;
        default: return Action::None;
    }
}

void Crawler::Update()
{
    const uint64_t nowUs = Deki::Time::GetTimeUs();
    const int place = m_OnTitle                  ? -3
                      : m_Game.GetInside() >= 0 ? -2
                      : m_Game.IsInVillage()    ? -1
                                                : m_Game.GetDepth();
    m_Stats.CountFrame(nowUs, m_World.Ray(), place);

    const int ms = static_cast<int>(Deki::Time::GetDeltaTimeF());
    // Behind an open menu the world stands still (once the hero has come to
    // rest): no torch flickers, nothing bobs, so the view is not drawn again
    // and the menu costs no frame.
    const bool held = !m_OnTitle && m_Game.GetMenu() != Menu::None && !m_Game.IsGliding();
    m_TimeMs += held ? 0 : static_cast<uint32_t>(ms);
    // A blow freezes the game a moment (hit-stop): the sword stays in the
    // monster, then all goes on.
    m_Game.Tick(held ? 0 : m_Effects.GameMs(ms));
    ActQueued();
    m_Toast.Tick(ms);
    if (m_Game.GetMenu() != Menu::Keys)
    {
        m_Keys.StopWaiting();
    }
    // Left a while, a fall goes home by itself.
    if (m_Cards.Tick(m_Game, ms, m_OnTitle) && m_Queued == Action::None)
    {
        m_Queued = Action::Restart;
    }
    if (!m_OnTitle)
    {
        m_Effects.Update(m_Game, m_World.Textures(), m_World.Ray().GetWidth(), m_World.Ray().GetHeight(), ms);
        PlaySounds(ms);
    }
    // The title has its tune; the game its sounds alone.
    m_Chip.SetMusic(m_OnTitle ? Chip::Music::Title : Chip::Music::None);
    const uint64_t prepareFrom = Deki::Time::GetTimeUs();
    PrepareView(ms);
    m_Stats.AddPrepare(Deki::Time::GetTimeUs() - prepareFrom);
}

void Crawler::ActQueued()
{
    const bool menuAction = m_Queued == Action::MenuUp || m_Queued == Action::MenuDown ||
                            m_Queued == Action::MenuSelect || m_Queued == Action::MenuClose;
    if (m_Queued == Action::None || (m_Game.IsGliding() && !menuAction))
    {
        return;
    }
    const bool wasDead = m_Game.IsDead();
    m_Game.Act(m_Queued);
    m_Queued = Action::None;
    if (m_Game.GetDeepest() > m_Deepest || m_Game.GetPagesKnown() > m_PagesKnown ||
        m_Game.GetLegendVersion() != m_SavedLegend)
    {
        m_Deepest = std::max(m_Game.GetDeepest(), m_Deepest);
        m_PagesKnown = m_Game.GetPagesKnown();
        m_Legend = m_Game.GetLegend();
        m_SavedLegend = m_Game.GetLegendVersion();
        Save();
    }
    if (wasDead && !m_Game.IsDead())
    {
        m_Cards.Revived(m_Game);
    }
    // The story told: back to the title, which now shows how it ended.
    if (m_Game.IsRunWon() && m_Game.GetMenu() == Menu::None)
    {
        ShowTitle(true);
    }
}

void Crawler::PlaySounds(int ms)
{
    // What changed, as sound.
    const bool speaking = m_Game.GetMenu() == Menu::Talk;
    std::array<Cue, CrawlerGame::kMaxCues> asked{};
    const int askedCount = m_Game.TakeCues(asked.data(), static_cast<int>(asked.size()));
    m_Cues.Update(m_Game, m_Effects.Heard(), speaking ? m_Cards.SpeechTyped(m_Game) : 0, 0, 0, asked.data(),
                  askedCount, ms, m_Chip);
    // How loud: kept once it is changed, with a coin to hear it by.
    if (m_Game.GetSoundVolume() != m_SavedVolume)
    {
        m_SavedVolume = m_Game.GetSoundVolume();
        m_Chip.SetVolume(m_SavedVolume);
        m_Chip.Play(Chip::Sfx::Coin);
        Save();
    }
}

void Crawler::PrepareView(int ms)
{
    if (m_OnTitle)
    {
        // The title's backdrop: the first room, turning slowly.
        m_TitleAngle += ms;
    }
    WorldView::Moment moment;
    moment.timeMs = m_TimeMs;
    moment.onTitle = m_OnTitle;
    moment.turn = m_TitleAngle / kTitleMsPerStep;
    moment.lightReach = lightReach;
    m_World.Prepare(m_Game, m_Effects, m_Stats, moment);
    m_Panel.SetKeyNames(m_Keys.Names(), m_Keys.Waiting());
    m_Panel.Build(m_Game, Looks::BillboardTextures(), m_World.Ray().GetWidth(), m_World.Ray().GetHeight(), m_OnTitle);
    m_Target = m_Game.GetTarget();
    TrackChanges();
    // Only a message just said shows. Other changes (a menu closed, MP back)
    // must not bring the last one back, and what is on a card of its own is
    // not said twice.
    m_Toast.Listen(m_Game, CardUp());
}

void Crawler::TrackChanges()
{
    Signature view;
    m_World.SignEye(view);
    view.Add(m_Panel.IsShown() ? static_cast<int32_t>(m_Game.GetVersion()) : -1);
    view.Add(ToastShown() ? m_Toast.Version() : -1);
    view.Add(ToastShown() ? std::min(m_Toast.Typed(), 64) : 64);
    m_Cards.Sign(view, m_Game, m_OnTitle);
    // A result, the keys menu's keys.
    view.Add(m_Game.GetWallBlows());
    view.Add(static_cast<int32_t>(m_Game.GetSpeechCount() * 31 + m_Game.GetResultCount()));
    view.Add(m_Keys.Waiting());
    for (const uint32_t bound : m_Keys.Keys())
    {
        view.Add(static_cast<int32_t>(bound));
    }
    // The prompt: what is ahead, what E does to it, a monster's health.
    view.Add(AddressOf(m_Target.name)).Add(AddressOf(m_Target.verb)).Add(m_Target.hp);
    view.Add(AddressOf(m_Target.detail)).Add(m_Game.GetTipsy() > 0);
    view.Add(m_Target.needGold * 16 + m_Target.needMaterial).Add(m_Target.haveGold * 64 + m_Target.haveMaterial);
    int flashKind = 0;
    view.Add(m_Game.FlashMs(flashKind)).Add(static_cast<int32_t>(m_Game.GetWeapon()));
    view.Add(m_OnTitle ? static_cast<int32_t>(m_TimeMs / 50) : -1);
    const bool village = m_Game.IsInVillage() && m_Game.GetInside() < 0;
    view.Add(village ? static_cast<int32_t>(m_Game.GetLegendVersion()) : -1).Add(m_Game.GetInside());
    view.Add(m_Game.GetLegend().disco && !m_OnTitle ? static_cast<int32_t>(m_TimeMs / 60) : -1);
    m_World.SignThings(view);

    const Cell hero = m_Game.GetHeroCell();
    Signature hud;
    hud.Add(static_cast<int32_t>(m_Game.GetVersion()))
        .Add(m_Game.GetHp())
        .Add((hero.x * 64 + hero.y) * 4 + m_Game.GetFacing());
    hud.Add(m_Game.GetXp()).Add(m_Game.GetMp()).Add(m_Game.GetShards() * 2 + m_Game.IsInSeam());
    for (int i = 0; i < m_Game.GetMonsterCount(); ++i)
    {
        const Monster& m = m_Game.GetMonster(i);
        hud.Add(m.alive ? m.at.x * 64 + m.at.y : -1);
    }
    hud.Add(m_Effects.GetHpTrail()).Add(m_Effects.GetGoldShown()).Add(m_Effects.GetLevelMs() > 0);

    m_ViewChanged = m_ViewChanged || view.Value() != m_ViewSignature || (!m_OnTitle && m_Effects.IsActive());
    m_HudChanged = m_HudChanged || hud.Value() != m_HudSignature;
    m_ViewSignature = view.Value();
    m_HudSignature = hud.Value();
}

bool Crawler::CardUp() const
{
    return !m_OnTitle && m_Game.GetMenu() == Menu::Talk;
}

bool Crawler::ToastShown() const
{
    return !m_OnTitle && !m_Panel.IsShown() && !m_Cards.EchoUp() && !CardUp() && m_Toast.IsUp() && !m_Game.IsDead();
}

bool Crawler::IsNativeScreen(const DekiRendering::RenderContext& ctx)
{
    if (ctx.format != Deki::ColorFormat::RGB565)
    {
        return false;
    }
    const int width = m_World.Ray().GetWidth();
    ScaledScreen::Placement placed;
    if (!GameScreenRect(ctx, placed))
    {
        const int fullWidth = ctx.viewWidth > 0 ? ctx.viewWidth : ctx.width;
        const int fullHeight = ctx.viewHeight > 0 ? ctx.viewHeight : ctx.height;
        return fullWidth == width && fullHeight == kScreenHeight;
    }
    return std::fabs(placed.left) < 0.5f && std::fabs(placed.top + ctx.viewTop) < 0.5f &&
           std::fabs(placed.right - width) < 0.5f && std::fabs(placed.bottom + ctx.viewTop - kScreenHeight) < 0.5f;
}

void Crawler::AddChanges(const DekiRendering::RenderContext& ctx, DekiRendering::DirtyRegion& changed)
{
    if (!IsNativeScreen(ctx))
    {
        // Scaled into a bigger frame: the game's screen rows are not the
        // frame's, so the whole frame, when anything changed.
        if (m_ViewChanged || m_HudChanged)
        {
            changed.Add(0, 0, ctx.viewWidth > 0 ? ctx.viewWidth : ctx.width,
                        ctx.viewHeight > 0 ? ctx.viewHeight : ctx.height);
        }
    }
    else
    {
        const int width = m_World.Ray().GetWidth();
        const int viewEnd = m_World.Ray().GetHeight();
        if (m_ViewChanged)
        {
            changed.Add(0, 0, width, viewEnd);
        }
        if (m_HudChanged)
        {
            changed.Add(0, viewEnd, width, kScreenHeight);
        }
    }
    // Reported once: the next frame starts from nothing changed.
    m_ViewChanged = false;
    m_HudChanged = false;
}

void Crawler::Draw(DekiRendering::RenderContext& ctx)
{
    // The game draws RGB565, the board's own format. A 32-bit frame (the
    // editor's Play view, a desktop window) gets the same picture through the
    // preview buffer, each pixel widened.
    const bool wide = ctx.format == Deki::ColorFormat::ARGB8888;
    if ((ctx.format != Deki::ColorFormat::RGB565 && !wide) || ctx.viewLeft != 0 ||
        (!wide && ctx.width < m_World.Ray().GetWidth()))
    {
        return;
    }
    if (!m_Ready)
    {
        // Not started: the editor showing the scene. A floor to look at.
        Setup();
        m_Game.NewRun(7);
        PrepareView(0);
    }
    // Only inside the part being redrawn (all of the buffer when empty), in
    // the view's own rows.
    int clipLeft = 0;
    int clipRight = ctx.width;
    int top = ctx.viewTop;
    int bottom = ctx.viewTop + ctx.height;
    if (!ctx.redraw.Empty())
    {
        clipLeft = ctx.redraw.left;
        clipRight = ctx.redraw.right;
        top = ctx.viewTop + ctx.redraw.top;
        bottom = ctx.viewTop + ctx.redraw.bottom;
    }
    // On the game's own screen the frame is the screen, drawn pixel for pixel.
    // Anywhere else (the editor's Scene View, a camera zoomed or moved) the
    // screen is drawn whole on its own and scaled into the camera's frame.
    if (!IsNativeScreen(ctx))
    {
        DrawScaled(ctx, clipLeft, clipRight, top, bottom, wide);
        return;
    }
    auto* rows = static_cast<uint16_t*>(static_cast<void*>(ctx.buffer));
    QuadBlit::BeforeWriting(ctx.buffer);
    DrawScreen(rows - ctx.viewTop * ctx.width, ctx.width * 2, top, bottom, clipLeft, clipRight);
    QuadBlit::NoteWritten(ctx.buffer);
}

void Crawler::DrawScaled(DekiRendering::RenderContext& ctx, int clipLeft, int clipRight, int top, int bottom,
                         bool wide)
{
    ScaledScreen::Placement placed;
    if (!GameScreenRect(ctx, placed))
    {
        // No camera to place it by: the whole frame, as on the board.
        const int fullWidth = ctx.viewWidth > 0 ? ctx.viewWidth : ctx.width;
        const int fullHeight = ctx.viewHeight > 0 ? ctx.viewHeight : ctx.height;
        placed.left = 0.0f;
        placed.top = static_cast<float>(-ctx.viewTop);
        placed.right = static_cast<float>(fullWidth);
        placed.bottom = static_cast<float>(fullHeight - ctx.viewTop);
    }
    const int width = m_World.Ray().GetWidth();
    const size_t pixels = static_cast<size_t>(width) * kScreenHeight;
    if (placed.right - placed.left < 1.0f || placed.bottom - placed.top < 1.0f ||
        !m_Preview.Allocate(pixels, Deki::Memory::External))
    {
        return;
    }
    DrawScreen(m_Preview.Data(), width * 2, 0, kScreenHeight, 0, width);
    ScaledScreen::Area area;
    area.x0 = std::max(clipLeft, static_cast<int>(std::ceil(placed.left)));
    area.x1 = std::min(clipRight, static_cast<int>(std::ceil(placed.right)));
    area.y0 = std::max(static_cast<int>(top - ctx.viewTop), static_cast<int>(std::ceil(placed.top)));
    area.y1 = std::min(static_cast<int>(bottom - ctx.viewTop), static_cast<int>(std::ceil(placed.bottom)));
    QuadBlit::BeforeWriting(ctx.buffer);
    ScaledScreen::Copy(std::span<const uint16_t>(m_Preview.Data(), pixels), width, kScreenHeight, placed, area,
                       ctx.buffer, ctx.width, wide);
    QuadBlit::NoteWritten(ctx.buffer);
}

bool Crawler::GameScreenRect(const DekiRendering::RenderContext& ctx, ScaledScreen::Placement& placed)
{
    DekiRendering::CameraComponent* camera = gameCamera.Get();
    if (!camera || !ctx.cam.valid)
    {
        return false;
    }
    // The camera sees orthoHeight metres down and as many across as the
    // screen's shape gives; its frame mapped through this frame's camera.
    const float halfH = camera->GetOrthoHeight() / 2.0f;
    const float halfW = halfH * m_World.Ray().GetWidth() / kScreenHeight;
    const float cx = camera->GetPositionX();
    const float cy = camera->GetPositionY();
    ctx.cam.WorldToScreen(cx - halfW, cy + halfH, placed.left, placed.top);
    ctx.cam.WorldToScreen(cx + halfW, cy - halfH, placed.right, placed.bottom);
    return true;
}

void Crawler::DrawScreen(uint16_t* rowsAt0, int strideBytes, int top, int bottom, int clipLeft, int clipRight)
{
    // `rowsAt0` is where screen row 0 would be; only rows [top, bottom) are
    // touched.
    const int stride = strideBytes / 2;
    const auto rowOf = [&](int screenRow) { return rowsAt0 + screenRow * stride; };
    const Raycaster& ray = m_World.Ray();

    // The 3D view: rows 0 .. viewHeight.
    const int viewEnd = ray.GetHeight();
    const int first = std::max(top, 0);
    const int last = std::min(bottom, viewEnd);
    if (first < last)
    {
        const uint64_t viewFrom = Deki::Time::GetTimeUs();
        m_World.Ray().RenderRows(rowOf(first), strideBytes, first, last - first, clipLeft, clipRight);
        const uint64_t overlaysFrom = Deki::Time::GetTimeUs();
        DrawOverlays(rowOf(first), stride, first, last - first, clipLeft, clipRight);
        m_Panel.DrawRows(rowOf(first), strideBytes, first, last - first, clipLeft, clipRight);
        const uint64_t overlaysTo = Deki::Time::GetTimeUs();
        m_Stats.AddView(overlaysFrom - viewFrom);
        m_Stats.AddOverlays(overlaysTo - overlaysFrom);
    }

    // The HUD's panel, bar and minimap: the rows below the view.
    const int hudFirst = std::max(top, viewEnd);
    if (hudFirst < bottom)
    {
        const uint64_t hudFrom = Deki::Time::GetTimeUs();
        Hud::Draw(rowOf(hudFirst), strideBytes, hudFirst - viewEnd, bottom - hudFirst, clipLeft, clipRight, m_Game,
                  m_Effects, ray.GetWidth(), kScreenHeight - viewEnd);
        m_Stats.AddHud(Deki::Time::GetTimeUs() - hudFrom);
    }
}

DUNGEON_HOT void Crawler::DrawOverlays(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft,
                                       int clipRight) const
{
    const int width = m_World.Ray().GetWidth();
    const int height = m_World.Ray().GetHeight();
    int spell = 0;
    const int flash = m_OnTitle ? 0 : m_Game.FlashMs(spell);
    if (flash > 0)
    {
        // The view tinted toward the spell's colour, fading out.
        ViewTints::Flash(dst, stride, rowCount, clipLeft, clipRight, width, Looks::SpellFlash(spell),
                         flash * 110 / 220);
    }
    if (m_Game.GetLegend().disco && !m_OnTitle)
    {
        ViewTints::Disco(dst, stride, firstRow, rowCount, clipLeft, clipRight, width, m_TimeMs);
    }
    if (m_OnTitle)
    {
        TitleLogo::Draw(dst, stride, firstRow, rowCount, clipLeft, clipRight, width);
        return;
    }
    if (!m_Panel.IsShown() && !m_Cards.EchoUp() && !CardUp() && !m_Game.IsDead())
    {
        TargetPrompt::Draw(dst, stride, firstRow, rowCount, clipLeft, clipRight, m_Target, m_Game.GetTipsy() > 0,
                           width);
    }
    m_Effects.Draw(dst, stride, firstRow, rowCount, clipLeft, clipRight);
    if (ToastShown())
    {
        m_Toast.Draw(dst, stride, firstRow, rowCount, clipLeft, clipRight, width, height);
    }
    m_Cards.Draw(dst, stride, firstRow, rowCount, clipLeft, clipRight, m_Game, width, height);
}

#if defined(DEKI_PICO)
// When the program cannot go on, the C++ library would print why, and for
// that it carries a name demangler of some 25 KB. Nobody reads it on the
// board: stop, and leave that out of the flash.
namespace __gnu_cxx
{
void __verbose_terminate_handler()
{
    std::abort();
}
}
#endif
