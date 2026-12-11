#include "screen/MenuPanel.h"

#include "render/Icon.h"
#include "render/SmoothText.h"
#include "screen/Paper.h"

#include <algorithm>
#include <cstddef>

namespace Dungeon
{

namespace
{

using SmoothText::Rgb;

// A see-through dark card, one warm accent, clean text.
constexpr uint16_t kCardTint = Rgb(20, 24, 34);
constexpr uint16_t kCardBorder = Rgb(58, 66, 84);
constexpr uint16_t kDivider = Rgb(52, 58, 74);
constexpr uint16_t kHighlight = Rgb(44, 51, 68);
constexpr uint16_t kText = Rgb(232, 234, 240);
constexpr uint16_t kDim = Rgb(139, 147, 161);
constexpr uint16_t kAccent = Rgb(245, 182, 66);
constexpr uint16_t kMp = Rgb(140, 185, 255);
constexpr int kLineHeight = 22;

constexpr int kPad = 14;

struct KeyHelp
{
    const char* key;
    const char* does;
};

// Who made the game: the same as CREDITS.md, a line each.
constexpr std::array<std::string_view, 6> kCredits = {
    "Pocket Dungeon by Kirbyrawr.",
    "Art, sounds and tune: Kirbyrawr,",
    "with AI assistance (PixelLab).",
    "Fonts: monogram by datagoblin (CC0),",
    "JetBrains Mono (SIL OFL 1.1).",
    "The game: Apache License 2.0.",
};

constexpr std::array<KeyHelp, 6> kKeys = { {
    { "Arrows", "Walk and turn" },
    { "Q  C", "Step aside" },
    { "E  Enter", "Use, talk, fight" },
    { "Space", "Wait a turn" },
    { "M", "Menu: bag, magic, keys" },
    { "Esc", "Close" },
} };

char Capital(char c)
{
    return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
}

}

void MenuPanel::AddText(int x, int y, uint16_t colour, std::string_view text, bool bold)
{
    if (m_TextCount >= kMaxTexts)
    {
        return;
    }
    Text& t = m_Texts[m_TextCount++];
    t.x = x;
    t.y = y;
    t.colour = colour;
    t.bold = bold;
    t.text.Assign(text);
}

void MenuPanel::AddIcon(const Texture* texture, int x, int y)
{
    if (m_IconCount >= kMaxIcons)
    {
        return;
    }
    Icon& icon = m_Icons[m_IconCount++];
    icon.texture = texture;
    icon.x = x;
    icon.y = y;
}

void MenuPanel::Build(const CrawlerGame& game, const CrawlerTextures& textures, int viewWidth, int viewHeight,
                      bool hidden)
{
    m_Paper = false;
    m_ViewWidth = viewWidth;
    m_ViewHeight = viewHeight;
    // An echo is heard on the dark (Transitions.h), not read from a panel.
    // Nor is someone speaking, or what a deed did: they have their own cards.
    const Menu open = game.GetMenu();
    const Menu menu = hidden || open == Menu::Echo || open == Menu::Talk || open == Menu::Result ? Menu::None : open;
    m_Shown = menu != Menu::None;
    m_TextCount = 0;
    m_IconCount = 0;
    m_HighlightY = -1;
    if (!m_Shown)
    {
        return;
    }
    m_X = 14;
    m_Y = 12;
    m_W = viewWidth - 28;
    const int left = m_X + kPad;
    const int right = m_X + m_W - kPad;

    if (menu == Menu::Book)
    {
        // A book or a note: its title over a rule, and its lines.
        const Lore::Book* book = game.GetReading();
        m_Paper = true;
        m_PaperHand = false;
        m_PaperTitle = book ? book->title : nullptr;
        m_PaperText = book ? book->text : "";
        m_PaperFooter.Clear();
        return;
    }

    if (menu == Menu::Page)
    {
        // A diary page: a loose leaf in his hand, its number at the foot.
        m_Paper = true;
        m_PaperHand = true;
        m_PaperTitle = nullptr;
        m_PaperText = CrawlerGame::PageText(game.GetPageShown());
        m_PaperFooter.Compose("- ", game.GetPageShown(), " -");
        return;
    }

    if (menu == Menu::Controls)
    {
        BuildControls(left);
    }
    else if (menu == Menu::Credits)
    {
        BuildCredits(left);
    }
    else if (menu == Menu::Thing)
    {
        BuildThing(game, left);
    }
    else if (menu == Menu::Descend)
    {
        BuildDescend(game, left);
    }
    else
    {
        BuildList(game, textures, menu, left, right);
    }
}

void MenuPanel::BuildControls(int left)
{
    // The keys, once: what each does.
    constexpr int kRows = static_cast<int>(kKeys.size());
    m_H = 40 + kRows * 20 + 34;
    AddText(left, m_Y + 10, kAccent, "CONTROLS", true);
    m_DividerY = m_Y + 32;
    for (int i = 0; i < kRows; ++i)
    {
        AddText(left, m_Y + 42 + i * 20, kAccent, kKeys[i].key, true);
        AddText(left + 92, m_Y + 42 + i * 20, kText, kKeys[i].does);
    }
    AddText(left, m_Y + m_H - 24, kDim, "Any key to start");
}

void MenuPanel::BuildCredits(int left)
{
    // Who made the game, shaped like the keys' card.
    constexpr int kRows = static_cast<int>(kCredits.size());
    m_H = 40 + kRows * 20 + 34;
    AddText(left, m_Y + 10, kAccent, "CREDITS", true);
    m_DividerY = m_Y + 32;
    for (int i = 0; i < kRows; ++i)
    {
        AddText(left, m_Y + 42 + i * 20, kText, kCredits[i]);
    }
    AddText(left, m_Y + m_H - 24, kDim, "Any key to close");
}

void MenuPanel::BuildThing(const CrawlerGame& game, int left)
{
    // A thing standing about: its name, what can be done with it (or
    // leave it), and what the hero knows of the chosen one. Kept short
    // and at the top, so the thing shows under it.
    const int count = game.GetMenuCount();
    m_Y = 6;
    m_H = 38 + (count + 1) * kLineHeight + 28;
    FixedString<32> title(game.GetThingName());
    for (std::size_t i = 0; i < title.Length(); ++i)
    {
        title[i] = Capital(title[i]);
    }
    AddText(left, m_Y + 9, kAccent, title, true);
    m_DividerY = m_Y + 30;
    const int cursor = game.GetMenuCursor();
    for (int i = 0; i <= count; ++i)
    {
        const int y = m_Y + 38 + i * kLineHeight;
        const bool chosen = i == cursor;
        if (chosen)
        {
            m_HighlightY = y - 3;
        }
        if (i == count)
        {
            AddText(left + 12, y + 1, chosen ? kText : kDim, "Leave it", chosen);
            continue;
        }
        const MenuEntry& e = game.GetMenuEntry(i);
        AddText(left + 12, y + 1, e.count > 0 ? kText : kDim, e.label, chosen);
    }
    AddText(left, m_Y + m_H - 23, kDim,
            cursor < count ? game.DeedHint(game.GetMenuEntry(cursor)) : game.GetThingAbout());
}

void MenuPanel::BuildDescend(const CrawlerGame& game, int left)
{
    // Standing on a way down: go, or not yet. Short and at the top, so
    // the hole shows under it.
    const bool village = game.IsInVillage();
    const int depth = game.GetDescendDepth();
    m_Y = 6;
    m_H = 38 + 2 * kLineHeight + 28;
    AddText(left, m_Y + 9, kAccent, village ? (depth > 1 ? "THE MINE LIFT" : "THE OLD WELL") : "THE WAY DOWN", true);
    m_DividerY = m_Y + 30;
    const int cursor = game.GetMenuCursor();
    for (int i = 0; i < 2; ++i)
    {
        const int y = m_Y + 38 + i * kLineHeight;
        const bool chosen = i == cursor;
        if (chosen)
        {
            m_HighlightY = y - 3;
        }
        AddText(left + 12, y + 1, chosen || i == 0 ? kText : kDim, i == 0 ? game.GetMenuEntry(0).label : "Not yet",
                chosen);
    }
    FixedString<40> hint;
    if (village)
    {
        hint.Compose("The dungeon. B", depth, ".");
    }
    else
    {
        hint.Compose("B", depth, ". Deeper, darker, better loot.");
    }
    AddText(left, m_Y + m_H - 23, kDim, cursor == 0 ? hint.View() : "It will still be here.");
}

void MenuPanel::BuildList(const CrawlerGame& game, const CrawlerTextures& textures, Menu menu, int left, int right)
{
    const auto& small = SmoothFont::kSmall;
    FixedString<32> line;
    // a help line made here, until it is added
    FixedString<40> have;
    const int count = game.GetMenuCount();
    // The ending has no Close line: it must be chosen.
    const bool ending = menu == Menu::Ending;
    const int rows = ending ? count : count + 1;
    // A long bag shows a window of its lines, moving with the chosen one.
    constexpr int kVisible = 7;
    const int shown = std::min(rows, kVisible);
    const int first = std::clamp(game.GetMenuCursor() - kVisible / 2, 0, rows - shown);
    m_H = 40 + shown * kLineHeight + 34;
    // The title, and the gold (or, for magic, the MP).
    const bool magic = menu == Menu::Magic;
    AddText(left, m_Y + 10, ending ? kAccent : kText,
            menu == Menu::Bag         ? "BAG"
            : magic                   ? "MAGIC"
            : ending                  ? "THE KEEPER FALLS"
            : menu == Menu::Main      ? "MENU"
            : menu == Menu::Keys      ? "CONTROLS"
            : menu == Menu::Fence     ? "ULF"
            : menu == Menu::Contracts ? "CONTRACTS"
            : menu == Menu::Notes     ? "NOTES"
                                      : "PUDDLE'S SHOP",
            true);
    if (magic)
    {
        line.Compose(game.GetMp(), " / ", game.GetMaxMp(), " MP");
    }
    else if (ending || menu == Menu::Bag || menu == Menu::Main || menu == Menu::Keys || menu == Menu::Contracts ||
             menu == Menu::Notes)
    {
        line.Clear();
    }
    else
    {
        // The gold that pays: the run's below, the village's at home.
        line.Compose(menu == Menu::Fence ? game.GetLegend().bank : game.GetGold(), " G");
    }
    AddText(right - SmoothText::Width(line, small), m_Y + 10, magic ? kMp : kAccent, line, true);
    m_DividerY = m_Y + 32;

    // A line per thing, then Close; the chosen one highlighted.
    const int firstLine = m_Y + 40;
    for (int i = first; i < first + shown; ++i)
    {
        const int y = firstLine + (i - first) * kLineHeight;
        const bool chosen = i == game.GetMenuCursor();
        if (chosen)
        {
            m_HighlightY = y - 3;
        }
        if (i == count)
        {
            AddText(left + 26, y + 1, chosen ? kText : kDim,
                    menu == Menu::Shop || menu == Menu::Fence ? "Leave" : "Close", chosen);
            continue;
        }
        const MenuEntry& e = game.GetMenuEntry(i);
        if (e.label)
        {
            // A line that is not a thing: feeding Puddle, an ending.
            AddIcon(e.spell >= 0 ? textures.spells[e.spell] : textures.items[static_cast<int>(e.item)], left + 2, y);
            AddText(left + 26, y + 1, menu == Menu::Main && e.count == 0 ? kDim : kText, e.label, chosen);
            if (menu == Menu::Shop && e.item != ItemKind::Note)
            {
                if (e.item == ItemKind::Snack)
                {
                    line.Compose(e.count, " / 3 fed");
                }
                else
                {
                    line.Compose('+', e.price, " G");
                }
                AddText(right - SmoothText::Width(line, small), y + 1, kAccent, line, true);
            }
            else if (menu == Menu::Main && e.price == 4)
            {
                // How loud the sounds are now.
                if (game.GetSoundVolume() > 0)
                {
                    line.Compose(game.GetSoundVolume(), '%');
                }
                else
                {
                    line.Assign("off");
                }
                AddText(right - SmoothText::Width(line, small), y + 1, kAccent, line, true);
            }
            else if (menu == Menu::Contracts)
            {
                // Where it stands: to be asked about, open, done, paid.
                static constexpr std::array<std::string_view, 4> kStates = { "?", "open", "return", "kept" };
                const std::string_view state = kStates[e.count & 3];
                AddText(right - SmoothText::Width(state, small), y + 1, e.count == 2 ? kAccent : kDim, state,
                        e.count == 2);
            }
            else if (menu == Menu::Keys && i < static_cast<int>(m_KeyNames.size()))
            {
                // The key it is on now, or that it waits for a new one.
                const std::string_view name = i == m_KeyWanted ? std::string_view("press a key") : m_KeyNames[i].View();
                AddText(right - SmoothText::Width(name, small), y + 1, kAccent, name, true);
            }
            continue;
        }
        if (magic)
        {
            const Spell spell = static_cast<Spell>(e.spell);
            AddIcon(textures.spells[e.spell], left + 2, y);
            const bool affordable = game.GetMp() >= e.price;
            AddText(left + 26, y + 1, affordable ? kText : kDim, CrawlerGame::SpellName(spell), chosen);
            line.Compose(e.price, " MP");
            AddText(right - SmoothText::Width(line, small), y + 1, affordable ? kMp : kDim, line, affordable);
            continue;
        }
        AddIcon(textures.items[static_cast<int>(e.item)], left + 2, y);
        const bool available = menu == Menu::Bag || e.count > 0;
        AddText(left + 26, y + 1, available ? kText : kDim, CrawlerGame::ItemName(e.item), chosen);
        if (menu == Menu::Bag)
        {
            line.Compose('x', e.count);
            AddText(right - SmoothText::Width(line, small), y + 1, kDim, line);
        }
        else
        {
            if (e.count > 0 || menu == Menu::Fence)
            {
                line.Compose(e.price, " G");
            }
            else
            {
                line.Assign("sold");
            }
            AddText(right - SmoothText::Width(line, small), y + 1, e.count > 0 ? kAccent : kDim, line, e.count > 0);
        }
    }

    // What the chosen thing does.
    const int cursor = game.GetMenuCursor();
    std::string_view help = cursor < count
                                ? (magic ? CrawlerGame::SpellHelp(static_cast<Spell>(game.GetMenuEntry(cursor).spell))
                                         : CrawlerGame::ItemHelp(game.GetMenuEntry(cursor).item))
                                : (menu == Menu::Bag || magic ? "" : "Go well. Come back with gold.");
    if (ending)
    {
        help = cursor == 0 ? "Halvard walks free. The dead rest." : "The hat, the staff, the gold. Yours.";
    }
    else if (menu == Menu::Main)
    {
        static constexpr std::array<const char*, 8> kHelp = {
            "What you carry.",           "What you can cast.",          "Home, with all you carry.",
            "Choose your keys.",         "How loud. Enter steps it.",   "What the town asked of you.",
            "What you have read.",       "Who made the game.",
        };
        const bool barred = cursor == 2 && cursor < count && game.GetMenuEntry(cursor).count == 0;
        help = cursor >= count || cursor >= static_cast<int>(kHelp.size()) ? ""
               : barred                                                    ? "Not while something hunts you."
                                                                           : kHelp[cursor];
    }
    else if (menu == Menu::Keys)
    {
        help = m_KeyWanted >= 0 ? "Press the new key. Esc keeps it." : cursor < count ? "Enter changes it." : "";
    }
    else if (menu == Menu::Notes)
    {
        static constexpr std::array<const char*, 3> kKinds = { "Left by someone before you.",
                                                               "A book you read on this descent.", "Halvard's diary." };
        help = count == 0 ? "Nothing read yet." : (cursor < count ? kKinds[game.GetMenuEntry(cursor).price % 3] : "");
    }
    else if (menu == Menu::Contracts)
    {
        help = count == 0 ? "Nobody has asked anything of you yet."
                          : (cursor < count ? game.GetContractHint(game.GetMenuEntry(cursor)) : "");
    }
    else if (menu == Menu::Fence)
    {
        // What the village has of it already.
        help = cursor >= count ? "He was never here." : "Hear what he knows.";
        if (cursor < count && !game.GetMenuEntry(cursor).label)
        {
            const int material = static_cast<int>(game.GetMenuEntry(cursor).item) - static_cast<int>(ItemKind::Moss);
            have.Compose("The village has ", game.GetLegend().materials[material], ' ',
                         Village::MaterialName(material), '.');
            help = have;
        }
    }
    else if (cursor < count && game.GetMenuEntry(cursor).label)
    {
        const ItemKind item = game.GetMenuEntry(cursor).item;
        help = item == ItemKind::Snack  ? "Three snacks and he shares a secret."
               : item == ItemKind::Note ? "Hear what he has heard."
                                        : "Gems and goblets, for gold.";
    }
    if (menu == Menu::Bag)
    {
        // This run's materials, for the village, by the title.
        for (int m = Village::kMaterials - 1, x = right; m >= 0; --m)
        {
            line.Compose(game.GetMaterial(m));
            x -= SmoothText::Width(line, small);
            AddText(x, m_Y + 10, kText, line, true);
            x -= 19;
            AddIcon(textures.items[static_cast<int>(ItemKind::Moss) + m], x, m_Y + 9);
            x -= 8;
        }
    }
    if (count == 0 && menu == Menu::Bag)
    {
        help = "Nothing yet.";
    }
    AddText(left, m_Y + m_H - 24, kDim, help);
    // More lines above or below the window.
    if (rows > shown)
    {
        const std::string_view more = first > 0 && first + shown < rows ? "^ v" : first > 0 ? "^" : "v";
        AddText(right - SmoothText::Width(more, small), m_Y + m_H - 24, kAccent, more, true);
    }
}

DUNGEON_HOT void MenuPanel::DrawRows(uint16_t* dst, int strideBytes, int firstRow, int rowCount, int clipLeft,
                                     int clipRight) const
{
    if (!m_Shown)
    {
        return;
    }
    const int stride = strideBytes / 2;
    if (m_Paper)
    {
        Paper::Draw(dst, stride, firstRow, rowCount, clipLeft, clipRight, m_ViewWidth, m_ViewHeight, m_PaperTitle,
                    m_PaperText, m_PaperFooter.Empty() ? nullptr : m_PaperFooter.CStr(), m_PaperHand);
        return;
    }
    const int x1 = m_X + m_W;
    SmoothText::Card(dst, stride, firstRow, rowCount, clipLeft, clipRight, m_X, m_Y, x1, m_Y + m_H, 6, kCardTint,
                     kCardBorder);
    SmoothText::Fill(dst, stride, firstRow, rowCount, clipLeft, clipRight, m_X + kPad, m_DividerY, x1 - kPad,
                     m_DividerY + 1, 0, kDivider);
    if (m_HighlightY >= 0)
    {
        SmoothText::Fill(dst, stride, firstRow, rowCount, clipLeft, clipRight, m_X + 8, m_HighlightY, x1 - 8,
                         m_HighlightY + kLineHeight, 4, kHighlight);
        SmoothText::Fill(dst, stride, firstRow, rowCount, clipLeft, clipRight, m_X + 8, m_HighlightY + 3, m_X + 11,
                         m_HighlightY + kLineHeight - 3, 1, kAccent);
    }
    // The icons.
    for (const Icon& icon : std::span(m_Icons).first(static_cast<std::size_t>(m_IconCount)))
    {
        if (icon.texture && icon.texture->index)
        {
            Dungeon::Icon::Draw(dst, stride, firstRow, rowCount, clipLeft, clipRight, icon.x, icon.y, *icon.texture);
        }
    }
    for (const Text& t : std::span(m_Texts).first(static_cast<std::size_t>(m_TextCount)))
    {
        SmoothText::Draw(dst, stride, firstRow, rowCount, clipLeft, clipRight, t.x, t.y, t.text, SmoothFont::kSmall,
                         t.colour, t.bold);
    }
}

}
