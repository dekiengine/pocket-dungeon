#pragma once

// The message box: what just happened, over the bottom of the view for a few
// seconds. Speech is typed out a letter at a time (MessageCard.h).

#include "common/FixedString.h"
#include "game/CrawlerGame.h"

#include <cstdint>
#include <string_view>

namespace Dungeon
{

class Toast
{
public:
    /// Shows the game's message when it said one since the last look, unless
    /// `onCard`: then it is on a card of its own and is not said twice. Only a
    /// message just said shows: other changes (a menu closed, MP back) must
    /// not bring the last one back.
    void Listen(const CrawlerGame& game, bool onCard);
    /// Takes the game's current message as new, the next time it listens.
    void ListenAfresh() { m_HeardCount = kNothingHeard; }

    void Tick(int ms) { m_MsLeft = m_MsLeft > ms ? m_MsLeft - ms : 0; }
    void Clear() { m_Text.Clear(); }

    /// True while it has words to show.
    bool IsUp() const { return !m_Text.Empty() && m_MsLeft > 0; }
    /// How many of its letters are out.
    int Typed() const;
    /// Counts up with every new message.
    int32_t Version() const { return m_Version; }

    void Draw(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight, int width,
              int height) const;

private:
    static constexpr uint32_t kNothingHeard = 0xFFFFFFFF;

    FixedString<CrawlerGame::kMessageLength> m_Text;
    // How long it stays in all, and how long it has left.
    int m_Length = 0;
    int m_MsLeft = 0;
    int32_t m_Version = 0;
    // The game's message count when it last listened.
    uint32_t m_HeardCount = kNothingHeard;
};

}
