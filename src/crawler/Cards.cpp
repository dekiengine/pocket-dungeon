#include "crawler/Cards.h"

#include "common/FixedString.h"
#include "screen/MessageCard.h"
#include "screen/Transitions.h"
#include "world/Lore.h"

#include <algorithm>

namespace Dungeon
{

void Cards::Reset()
{
    m_Place = kNoPlace;
    m_PlaceMs = 0;
}

void Cards::Revived(const CrawlerGame& game)
{
    m_DeadMs = 0;
    m_ShownInside = game.GetInside();
}

bool Cards::Tick(const CrawlerGame& game, int ms, bool onTitle)
{
    m_FadeInMs = std::max(m_FadeInMs - ms, 0);
    const Menu menu = game.GetMenu();
    if (!onTitle && menu == Menu::Talk)
    {
        // A new speech starts from its first letter.
        m_TalkMs = game.GetSpeechCount() != m_TalkSeen ? 0 : std::min(m_TalkMs + ms, kTalkMostMs);
        m_TalkSeen = game.GetSpeechCount();
    }
    if (!onTitle && menu == Menu::Echo)
    {
        // An echo stone speaks: counted until all of it is up.
        const int most = Transitions::EchoShownMs(game.GetEchoShown() >= Lore::kEchoes);
        m_EchoMs = std::min(m_EchoMs + ms, most);
    }
    else if (m_EchoMs > 0)
    {
        // Heard: the view comes back out of the dark.
        m_EchoMs = 0;
        FadeIn(kEchoFadeMs);
    }
    bool fallOver = false;
    if (!onTitle && game.IsDead())
    {
        m_DeadMs += ms;
        fallOver = m_DeadMs >= Transitions::FallLength(game);
    }
    m_PlaceMs = std::max(m_PlaceMs - ms, 0);
    if (!onTitle && PlaceKey(game) != m_Place)
    {
        // Somewhere new: its name on black first.
        m_Place = PlaceKey(game);
        m_PlaceMs = Transitions::kPlaceMs;
        m_ShownInside = game.GetInside();
    }
    if (game.GetInside() != m_ShownInside)
    {
        // Through a door: a blink of dark.
        m_ShownInside = game.GetInside();
        FadeIn(kDoorFadeMs);
    }
    return fallOver;
}

bool Cards::HidesView() const
{
    return m_PlaceMs > Transitions::kPlaceOutMs;
}

bool Cards::FallSkippable() const
{
    return m_DeadMs >= Transitions::kFallSkipMs;
}

bool Cards::EchoKey(const CrawlerGame& game)
{
    const int shown = Transitions::EchoShownMs(game.GetEchoShown() >= Lore::kEchoes);
    if (m_EchoMs >= shown)
    {
        return true;
    }
    if (m_EchoMs >= Transitions::kEchoKeyMs)
    {
        m_EchoMs = shown;
    }
    return false;
}

bool Cards::TalkKey(const CrawlerGame& game)
{
    if (SpeechTyped(game) < MessageCard::Letters(game.GetSpeech()))
    {
        m_TalkMs = kTalkMostMs;
        return false;
    }
    return true;
}

int Cards::SpeechTyped(const CrawlerGame& game) const
{
    return MessageCard::Typed(game.GetSpeech(), m_TalkMs);
}

void Cards::Sign(Signature& view, const CrawlerGame& game, bool onTitle) const
{
    view.Add(game.IsDead() ? m_DeadMs / 30 : -1).Add(m_FadeInMs / 30).Add(m_PlaceMs / 30);
    view.Add(m_EchoMs / 30);
    const Menu open = onTitle ? Menu::None : game.GetMenu();
    view.Add(open == Menu::Talk ? SpeechTyped(game) : -1);
}

void Cards::Draw(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight,
                 const CrawlerGame& game, int width, int height) const
{
    if (game.IsDead())
    {
        Transitions::DrawFall(dst, stride, firstRow, rowCount, clipLeft, clipRight, width, height, game, m_DeadMs);
    }
    else if (m_FadeInMs > 0)
    {
        // Out of the dark: black, easing back to the view.
        Transitions::Darken(dst, stride, rowCount, clipLeft, clipRight, width, m_FadeInMs * 255 / m_FadeInLength);
    }
    if (game.GetMenu() == Menu::Talk)
    {
        const char* speech = game.GetSpeech();
        const int typed = SpeechTyped(game);
        MessageCard::Draw(dst, stride, firstRow, rowCount, clipLeft, clipRight, width, height, speech, typed,
                          typed >= MessageCard::Letters(speech));
    }
    if (m_EchoMs > 0)
    {
        const int echo = game.GetEchoShown();
        Transitions::DrawEcho(dst, stride, firstRow, rowCount, clipLeft, clipRight, width, height, Lore::GetEcho(echo),
                              echo >= Lore::kEchoes, m_EchoMs);
    }
    if (m_PlaceMs > 0)
    {
        // The village has no floor; the seam is floor 0.
        const char* name = "Last Hearth";
        FixedString<8> floor;
        if (game.IsInSeam())
        {
            name = "The Seam";
            floor.Assign("B0");
        }
        else if (!game.IsInVillage())
        {
            name = CrawlerGame::ZoneName(game.GetZone());
            floor.Assign("B").AppendNumber(game.GetDepth());
        }
        Transitions::DrawPlace(dst, stride, firstRow, rowCount, clipLeft, clipRight, width, height, name,
                               floor.CStr(), m_PlaceMs);
    }
}

int32_t Cards::PlaceKey(const CrawlerGame& game)
{
    if (game.IsInVillage())
    {
        return -1;
    }
    return game.IsInSeam() ? -2 : game.GetDepth();
}

void Cards::FadeIn(int ms)
{
    m_FadeInMs = ms;
    m_FadeInLength = ms;
}

}
