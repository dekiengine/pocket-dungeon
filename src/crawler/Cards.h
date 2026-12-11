#pragma once

// What covers the 3D view for a while, and the timers behind it: falling
// (black, and lines of text before home), an echo stone speaking, someone
// speaking (typed out a letter at a time), a new place's name on black, and
// the blink of dark through a building's door or after an echo.

#include "common/Signature.h"
#include "game/CrawlerGame.h"

#include <cstdint>

namespace Dungeon
{

class Cards
{
public:
    /// Back to the title: the first place shows its card once the game starts.
    void Reset();
    /// Home again after a fall: the village's card takes it from the dark.
    void Revived(const CrawlerGame& game);
    /// Moves every timer on by `ms`. True once the fall has lasted long enough
    /// to go home by itself.
    bool Tick(const CrawlerGame& game, int ms, bool onTitle);

    /// True while a new place is still dark: keys wait.
    bool HidesView() const;
    /// True once a key may cut the fall short.
    bool FallSkippable() const;
    /// A key while an echo speaks: true when it should go; before that, all
    /// its lines come up.
    bool EchoKey(const CrawlerGame& game);
    /// A key while someone speaks: true when they should go; before that, all
    /// their words come out.
    bool TalkKey(const CrawlerGame& game);

    bool EchoUp() const { return m_EchoMs > 0; }
    /// How many letters of the speech are out.
    int SpeechTyped(const CrawlerGame& game) const;

    /// Adds what the cards show to `view`, for telling whether it changed.
    void Sign(Signature& view, const CrawlerGame& game, bool onTitle) const;

    /// Draws the cards over view rows [firstRow, firstRow + rowCount) of a
    /// view `width` by `height`, into `dst` (the first of those rows, one every
    /// `stride` pixels), only in columns [clipLeft, clipRight).
    void Draw(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight,
              const CrawlerGame& game, int width, int height) const;

private:
    static constexpr int32_t kNoPlace = -1000000;
    // A blink of dark through a building's door, and the view coming back
    // after an echo, in ms.
    static constexpr int kDoorFadeMs = 250;
    static constexpr int kEchoFadeMs = 400;
    // Long enough for any speech to be all out.
    static constexpr int kTalkMostMs = 60000;

    /// Which place the hero is in: a floor's depth, the village or the seam.
    static int32_t PlaceKey(const CrawlerGame& game);
    void FadeIn(int ms);

    int m_DeadMs = 0;
    // How long an echo stone has been speaking (0: none is).
    int m_EchoMs = 0;
    // Someone speaking: how long, and which of the game's speeches that is.
    int m_TalkMs = 0;
    uint32_t m_TalkSeen = 0;
    int m_FadeInMs = 0;
    int m_FadeInLength = 1;
    int m_ShownInside = -1;
    // Which place the card was last shown for, and how long it has left.
    int32_t m_Place = kNoPlace;
    int m_PlaceMs = 0;
};

}
