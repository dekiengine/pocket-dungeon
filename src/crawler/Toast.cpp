#include "crawler/Toast.h"

#include "screen/MessageCard.h"

namespace Dungeon
{

void Toast::Listen(const CrawlerGame& game, bool onCard)
{
    if (game.GetMessageCount() == m_HeardCount)
    {
        return;
    }
    m_HeardCount = game.GetMessageCount();
    if (onCard)
    {
        return;
    }
    const std::string_view message = game.GetMessage();
    if (!message.empty())
    {
        m_Text.Assign(message);
        m_Length = MessageCard::ShownMs(m_Text.CStr());
        m_MsLeft = m_Length;
        ++m_Version;
    }
}

int Toast::Typed() const
{
    return MessageCard::Typed(m_Text.CStr(), m_Length - m_MsLeft);
}

void Toast::Draw(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight, int width,
                 int height) const
{
    MessageCard::Draw(dst, stride, firstRow, rowCount, clipLeft, clipRight, width, height, m_Text.CStr(), Typed());
}

}
