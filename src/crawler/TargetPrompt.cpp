#include "crawler/TargetPrompt.h"

#include "common/FixedString.h"
#include "common/Hot.h"
#include "crawler/HudStyle.h"
#include "crawler/Looks.h"
#include "render/Icon.h"
#include "render/SmoothText.h"
#include "world/Village.h"

#include <algorithm>
#include <string_view>

namespace Dungeon::TargetPrompt
{

namespace
{

using namespace HudStyle;

constexpr int kTop = 6;
constexpr uint16_t kEnough = SmoothText::Rgb(120, 220, 120);
constexpr uint16_t kShort = SmoothText::Rgb(240, 110, 100);
// The key's letter on its amber chip.
constexpr uint16_t kKeyLetter = SmoothText::Rgb(20, 24, 34);

// What the prompt draws with: the rows it draws into, and the view's width.
class Painter
{
public:
    Painter(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight, int width)
        : m_Dst(dst), m_Stride(stride), m_FirstRow(firstRow), m_RowCount(rowCount), m_ClipLeft(clipLeft),
          m_ClipRight(clipRight), m_Width(width)
    {
    }

    int Width() const { return m_Width; }

    void Text(int x, int y, std::string_view text, uint16_t colour, bool bold) const
    {
        SmoothText::Draw(m_Dst, m_Stride, m_FirstRow, m_RowCount, m_ClipLeft, m_ClipRight, x, y, text,
                         SmoothFont::kSmall, colour, bold);
    }
    void Card(int x0, int y0, int x1, int y1) const
    {
        SmoothText::Card(m_Dst, m_Stride, m_FirstRow, m_RowCount, m_ClipLeft, m_ClipRight, x0, y0, x1, y1, 6, kCardTint,
                         kCardBorder);
    }
    void Fill(int x0, int y0, int x1, int y1, int radius, uint16_t colour) const
    {
        SmoothText::Fill(m_Dst, m_Stride, m_FirstRow, m_RowCount, m_ClipLeft, m_ClipRight, x0, y0, x1, y1, radius,
                         colour);
    }
    void Icon(int x, int y, const Texture& texture) const
    {
        Icon::Draw(m_Dst, m_Stride, m_FirstRow, m_RowCount, m_ClipLeft, m_ClipRight, x, y, texture);
    }
    // The use key in an amber chip at (x, y).
    void KeyChip(int x, int y) const
    {
        Fill(x, y + 1, x + 14, y + 16, 3, kAccent);
        Text(x + 4, y, "E", kKeyLetter, true);
    }

private:
    uint16_t* m_Dst;
    int m_Stride;
    int m_FirstRow;
    int m_RowCount;
    int m_ClipLeft;
    int m_ClipRight;
    int m_Width;
};

int TextWidth(std::string_view text)
{
    return SmoothText::Width(text, SmoothFont::kSmall);
}

// A foe: its name over its health, at the top of the view.
DUNGEON_HOT void DrawFoe(const Painter& paint, const Target& t, std::string_view name)
{
    constexpr int kBar = 140;
    const int width = paint.Width();
    const int nameWidth = TextWidth(name);
    const int cardWidth = std::max(nameWidth, kBar) + 28;
    const int x0 = (width - cardWidth) / 2;
    paint.Card(x0, kTop, x0 + cardWidth, kTop + 38);
    paint.Text((width - nameWidth) / 2, kTop + 4, name, kText, true);
    const int barX = (width - kBar) / 2;
    const int filled = t.maxHp > 0 ? kBar * std::max(t.hp, 0) / t.maxHp : 0;
    paint.Fill(barX, kTop + 25, barX + kBar, kTop + 31, 2, kTrack);
    if (filled > 0)
    {
        paint.Fill(barX, kTop + 25, barX + filled, kTop + 31, 2, kHp);
    }
}

// Something to raise: what it gives, then what it costs beside what the
// village has, each green once there is enough, and the key when both are.
DUNGEON_HOT void DrawBuilding(const Painter& paint, const Target& t, std::string_view name)
{
    const int width = paint.Width();
    FixedString<24> gold;
    gold.AppendNumber(t.haveGold).Append(" / ").AppendNumber(t.needGold);
    FixedString<24> material;
    material.AppendNumber(t.haveMaterial)
        .Append(" / ")
        .AppendNumber(t.needMaterial)
        .Append(' ')
        .Append(Village::MaterialName(t.material));
    const int nameWidth = TextWidth(name);
    const int goldWidth = 20 + TextWidth(gold);
    const int materialWidth = 20 + TextWidth(material);
    const int costWidth = goldWidth + 18 + materialWidth;
    const int gainWidth = t.gain ? TextWidth(t.gain) : 0;
    const bool enough = t.haveGold >= t.needGold && t.haveMaterial >= t.needMaterial;
    const std::string_view last = t.verb ? t.verb : (enough ? "Step up to it." : "Not enough yet.");
    const int lastWidth = (t.verb ? 20 : 0) + TextWidth(last);
    const int cardWidth = std::min(std::max({ nameWidth, costWidth, gainWidth, lastWidth }) + 28, width - 16);
    const int x0 = (width - cardWidth) / 2;
    paint.Card(x0, kTop, x0 + cardWidth, kTop + 8 + 4 * 18 + 4);
    int y = kTop + 4;
    paint.Text((width - nameWidth) / 2, y, name, kText, true);
    y += 18;
    if (t.gain)
    {
        paint.Text((width - gainWidth) / 2, y, t.gain, kAccent, false);
    }
    y += 20;
    const CrawlerTextures& textures = Looks::BillboardTextures();
    int x = (width - costWidth) / 2;
    paint.Icon(x, y, *textures.items[static_cast<int>(ItemKind::Gold)]);
    paint.Text(x + 20, y, gold, t.haveGold >= t.needGold ? kEnough : kShort, true);
    x += goldWidth + 18;
    paint.Icon(x, y, *textures.items[static_cast<int>(ItemKind::Moss) + t.material]);
    paint.Text(x + 20, y, material, t.haveMaterial >= t.needMaterial ? kEnough : kShort, true);
    y += 20;
    x = (width - lastWidth) / 2;
    if (t.verb)
    {
        paint.KeyChip(x, y);
        x += 20;
    }
    paint.Text(x, y, last, t.verb ? kAccent : kDim, t.verb != nullptr);
}

// A thing: its name, the key and what it does, and a line about it.
DUNGEON_HOT void DrawThing(const Painter& paint, const Target& t, std::string_view name)
{
    const int width = paint.Width();
    const int nameWidth = TextWidth(name);
    const int verbWidth = t.verb ? 20 + TextWidth(t.verb) : 0;
    const int detailWidth = t.detail ? TextWidth(t.detail) : 0;
    const int cardWidth = std::min(std::max({ nameWidth, verbWidth, detailWidth }) + 24, width - 16);
    const int rows = 1 + (t.verb ? 1 : 0) + (t.detail ? 1 : 0);
    const int x0 = (width - cardWidth) / 2;
    paint.Card(x0, kTop, x0 + cardWidth, kTop + 8 + rows * 18);
    int y = kTop + 4;
    paint.Text((width - nameWidth) / 2, y, name, kText, true);
    y += 18;
    if (t.verb)
    {
        const int x = (width - verbWidth) / 2;
        paint.KeyChip(x, y);
        paint.Text(x + 20, y, t.verb, kAccent, true);
        y += 18;
    }
    if (t.detail)
    {
        paint.Text((width - detailWidth) / 2, y, t.detail, kDim, false);
    }
}

}

DUNGEON_HOT void Draw(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight,
                      const Target& target, bool tipsy, int width)
{
    const Painter paint(dst, stride, firstRow, rowCount, clipLeft, clipRight, width);
    if (tipsy)
    {
        constexpr std::string_view kTipsy = "TIPSY";
        paint.Card(8, 70, 8 + TextWidth(kTipsy) + 16, 92);
        paint.Text(16, 72, kTipsy, kAccent, true);
    }
    if (!target.name)
    {
        return;
    }
    // Its name, the first letter up.
    FixedString<32> name(target.name);
    if (name[0] >= 'a' && name[0] <= 'z')
    {
        name[0] = static_cast<char>(name[0] - 'a' + 'A');
    }
    if (target.hp >= 0)
    {
        DrawFoe(paint, target, name);
    }
    else if (target.needGold >= 0)
    {
        DrawBuilding(paint, target, name);
    }
    else
    {
        DrawThing(paint, target, name);
    }
}

}
