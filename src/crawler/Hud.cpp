#include "crawler/Hud.h"

#include "common/FixedString.h"
#include "crawler/HudStyle.h"
#include "crawler/Looks.h"
#include "render/Icon.h"
#include "render/SmoothText.h"

#include <algorithm>
#include <array>
#include <string_view>

namespace Dungeon::Hud
{

namespace
{

using namespace HudStyle;

// The minimap's colours.
constexpr uint16_t kMapFacing = 0x8C40;
constexpr uint16_t kMapShrine = 0xFC9F;
constexpr uint16_t kMapWall = 0x5AEB;
constexpr uint16_t kMapFloor = 0x2124;
constexpr uint16_t kMapHero = 0xFFE0;
constexpr uint16_t kMapMonster = 0xF800;
constexpr uint16_t kMapStairs = 0x3D9F;
// A cracked wall once a scroll shows it, and the impossible door.
constexpr uint16_t kMapSecret = 0xA81F;
// A vault's door.
constexpr uint16_t kMapDoor = 0xC440;
// An echo stone: it glows, so it shows.
constexpr uint16_t kMapEcho = 0x5F1F;
// Puddle.
constexpr uint16_t kMapMerchant = 0x2FE5;
constexpr uint16_t kMapFountain = 0x5DDF;
constexpr uint16_t kMapTrap = 0xF2A0;

// The minimap: a tile is kMapCell pixels, kMapRight from the HUD's right edge.
constexpr int kMapCell = 3;
constexpr int kMapRight = 9;
constexpr int kMapTop = 7;

// Where the bars sit, in HUD rows and columns.
constexpr int kLeft = 12;
constexpr int kBarWidth = 138;
constexpr int kHpBarY = 22;
constexpr int kMpBarY = 29;
constexpr int kXpBarX = 52;
constexpr int kXpBarY = 66;
constexpr int kXpWidth = 96;
constexpr int kDepthX = 164;

constexpr std::array<int, 4> kDx{ 1, 0, -1, 0 };
constexpr std::array<int, 4> kDy{ 0, 1, 0, -1 };

// Zone names in two short lines ("The Sunken Reach": SUNKEN / REACH).
constexpr std::array<std::array<std::string_view, 2>, kZones> kZoneLines{ {
    { "WEEPING", "HALLS" },
    { "THE", "OSSUARY" },
    { "SUNKEN", "REACH" },
    { "CINDER", "FOUNDRY" },
} };
// Inside a building, its name.
constexpr std::array<std::string_view, Village::kBuildings> kBuildingNames{
    "SMITHY", "APOTHECARY", "TAVERN", "TOWER", "BANK", "LIFT",
};

// A bar of height h with rounded ends: is (x, row) inside it?
bool InBar(int x, int row, int x0, int y0, int w, int h)
{
    if (row < y0 || row >= y0 + h || x < x0 || x >= x0 + w)
    {
        return false;
    }
    const bool endRow = row == y0 || row == y0 + h - 1;
    return !(endRow && (x == x0 || x == x0 + w - 1));
}

// The colour of tile `c` on the minimap.
uint16_t MapColour(const CrawlerGame& game, Cell c, Cell hero, Cell ahead)
{
    const DungeonMap& map = game.GetMap();
    uint16_t colour = kMapFloor;
    const Tile tile = map.At(c);
    if (tile == Tile::Wall || tile == Tile::Void || tile == Tile::LooseBrick)
    {
        colour = kMapWall;
    }
    else if (tile == Tile::SecretWall)
    {
        colour = game.KnowsSecrets() ? kMapSecret : kMapWall;
    }
    else if (tile == Tile::Door)
    {
        colour = kMapDoor;
    }
    else if (tile == Tile::EchoWall)
    {
        colour = kMapEcho;
    }
    else if (tile == Tile::Stairs)
    {
        colour = kMapStairs;
    }
    else if (game.HasKnownTrap(c))
    {
        colour = kMapTrap;
    }
    if (map.LookAt(c) == FloorLook::Rune)
    {
        colour = kMapSecret;
    }
    const int feature = game.FeatureAt(c);
    if (feature >= 0)
    {
        const FeatureKind kind = game.GetFeature(feature).kind;
        colour = kind == FeatureKind::Merchant ? kMapMerchant : kind == FeatureKind::Shrine ? kMapShrine : kMapFountain;
    }
    if (map.IsVisible(c) && game.MonsterAt(c) >= 0)
    {
        colour = kMapMonster;
    }
    if (c == ahead && colour == kMapFloor)
    {
        colour = kMapFacing;
    }
    if (c == hero)
    {
        colour = kMapHero;
    }
    return colour;
}

// The panel, the bars and the minimap: everything but the words and icons.
// Each row is drawn whole into a line, then the part inside the clip is copied
// out.
void DrawPanel(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight,
               const CrawlerGame& game, const ViewEffects& effects, int width, int height)
{
    std::array<uint16_t, Raycaster::kMaxWidth> line{};
    const DungeonMap& map = game.GetMap();
    const int mapWidth = kMapWidth * kMapCell;
    const int mapLeft = width - kMapRight - mapWidth;
    const int mapBottom = kMapTop + kMapHeight * kMapCell;
    const int hp = game.GetHp();
    const int maxHp = game.GetMaxHp() > 0 ? game.GetMaxHp() : 1;
    const int filled = kBarWidth * hp / maxHp;
    const int trail = effects.GetHpTrail();
    const int trailFilled = trail > hp * 16 ? kBarWidth * trail / (16 * maxHp) : filled;
    const uint16_t hpColour = SmoothText::Mix(kHpLow, kHp, 256 * hp / maxHp);
    const int maxMp = game.GetMaxMp() > 0 ? game.GetMaxMp() : 1;
    const int mpFilled = kBarWidth * game.GetMp() / maxMp;
    const int xpFilled = kXpWidth * game.GetXp() / (game.GetXpNeeded() > 0 ? game.GetXpNeeded() : 1);
    const Cell hero = game.GetHeroCell();
    const Cell ahead{ hero.x + kDx[game.GetFacing()], hero.y + kDy[game.GetFacing()] };

    for (int i = 0; i < rowCount; ++i)
    {
        const int row = firstRow + i;
        // The panel: dark, a little lighter toward the bottom, a hairline on top.
        line.fill(row == 0 ? kDivider : SmoothText::Mix(kPanelTop, kPanelBottom, row * 256 / height));
        // HP: a slim bar with rounded ends, lit along its top.
        for (int x = kLeft; x < kLeft + kBarWidth; ++x)
        {
            if (InBar(x, row, kLeft, kHpBarY, kBarWidth, 5))
            {
                line[x] = x - kLeft < filled        ? (row == kHpBarY ? kHpLight : hpColour)
                          : x - kLeft < trailFilled ? ViewEffects::kTrailColour
                                                    : kTrack;
            }
        }
        // MP: thinner, blue, under it.
        for (int x = kLeft; x < kLeft + kBarWidth; ++x)
        {
            if (InBar(x, row, kLeft, kMpBarY, kBarWidth, 3))
            {
                line[x] = x - kLeft < mpFilled ? (row == kMpBarY ? kMpLight : kMp) : kTrack;
            }
        }
        // Experience: thinner, in the accent (not at home).
        for (int x = kXpBarX; x < kXpBarX + kXpWidth && !game.IsInVillage(); ++x)
        {
            if (InBar(x, row, kXpBarX, kXpBarY, kXpWidth, 3))
            {
                line[x] = x - kXpBarX < xpFilled ? kAccent : kTrack;
            }
        }
        // The minimap on its own darker card.
        if (row >= kMapTop - 3 && row < mapBottom + 3)
        {
            for (int x = mapLeft - 3; x < mapLeft + mapWidth + 3; ++x)
            {
                const bool corner =
                    (row == kMapTop - 3 || row == mapBottom + 2) && (x == mapLeft - 3 || x == mapLeft + mapWidth + 2);
                if (!corner)
                {
                    line[x] = kMapPanel;
                }
            }
        }
        const int mapRow = (row - kMapTop) / kMapCell;
        if (row >= kMapTop && mapRow < kMapHeight)
        {
            for (int cx = 0; cx < kMapWidth; ++cx)
            {
                const Cell c{ cx, mapRow };
                if (map.IsSeen(c))
                {
                    const uint16_t colour = MapColour(game, c, hero, ahead);
                    std::fill_n(line.begin() + mapLeft + cx * kMapCell, kMapCell, colour);
                }
            }
        }
        uint16_t* target = dst + i * stride;
        for (int x = clipLeft; x < clipRight && x < width; ++x)
        {
            target[x] = line[x];
        }
    }
}

}

void Draw(uint16_t* dst, int strideBytes, int firstRow, int rowCount, int clipLeft, int clipRight,
          const CrawlerGame& game, const ViewEffects& effects, int width, int height)
{
    const int stride = strideBytes / 2;
    DrawPanel(dst, stride, firstRow, rowCount, clipLeft, clipRight, game, effects, width, height);

    // Words and icons on top.
    using SmoothFont::kLarge;
    using SmoothFont::kSmall;
    const auto text = [&](int x, int y, std::string_view words, const SmoothFont::Face& face, uint16_t colour,
                          bool bold = false)
    { SmoothText::Draw(dst, stride, firstRow, rowCount, clipLeft, clipRight, x, y, words, face, colour, bold); };
    const auto icon = [&](int x, int y, const Texture& texture)
    { Icon::Draw(dst, stride, firstRow, rowCount, clipLeft, clipRight, x, y, texture); };
    const CrawlerTextures& textures = Looks::BillboardTextures();
    const auto itemTexture = [&](ItemKind kind) -> const Texture& { return *textures.items[static_cast<int>(kind)]; };
    FixedString<24> words;

    // HP on the left, MP on the right, each label dim and its numbers bold.
    text(kLeft, 4, "HP", kSmall, kDim);
    words.Assign("").AppendNumber(game.GetHp()).Append('/').AppendNumber(game.GetMaxHp());
    text(kLeft + 21, 4, words, kSmall, kText, true);
    words.Assign("").AppendNumber(game.GetMp()).Append('/').AppendNumber(game.GetMaxMp());
    const int mpWidth = SmoothText::Width(words, kSmall);
    text(kLeft + kBarWidth - mpWidth, 4, words, kSmall, kMpLight, true);
    text(kLeft + kBarWidth - mpWidth - 21, 4, "MP", kSmall, kDim);

    // Attack, defence and gold: an icon and a number each. The gold is the
    // bank's at home, and rolls up as it comes in.
    const int weapon = static_cast<int>(ItemKind::Blade) + static_cast<int>(game.GetWeapon());
    icon(kLeft - 2, 38, *textures.items[weapon]);
    words.Assign("").AppendNumber(game.GetAttack());
    text(kLeft + 16, 38, words, kSmall, kText, true);
    icon(kLeft + 46, 38, itemTexture(ItemKind::Shield));
    words.Assign("").AppendNumber(game.GetDefense());
    text(kLeft + 64, 38, words, kSmall, kText, true);
    const int gold = effects.GetGoldShown() >= 0 ? effects.GetGoldShown()
                     : game.IsInVillage()        ? game.GetLegend().bank
                                                 : game.GetGold();
    icon(kLeft + 94, 38, itemTexture(ItemKind::Gold));
    words.Assign("").AppendNumber(gold);
    text(kLeft + 112, 38, words, kSmall, effects.IsGoldRolling() ? ViewEffects::kCoinLight : kAccent, true);

    if (game.IsInVillage())
    {
        // At home: the materials in the store, for building.
        for (int m = 0; m < Village::kMaterials; ++m)
        {
            const int x = kLeft - 2 + m * 36;
            icon(x, 58, *textures.items[static_cast<int>(ItemKind::Moss) + m]);
            words.Assign("").AppendNumber(game.GetLegend().materials[m]);
            text(x + 18, 58, words, kSmall, kText, true);
        }
    }
    else
    {
        // The level, flashing just after it went up.
        const bool flash = effects.GetLevelMs() > 0 && (effects.GetLevelMs() / 120) % 2 == 0;
        words.Assign("LV ").AppendNumber(game.GetLevel());
        text(kLeft, 59, words, kSmall, flash ? ViewEffects::kLevelColour : kText, true);
    }

    // The depth, big, and the zone under it.
    if (game.IsInVillage())
    {
        words.Assign("HOME");
    }
    else if (game.IsInSeam())
    {
        words.Assign("B0");
    }
    else
    {
        words.Assign("B").AppendNumber(game.GetDepth());
    }
    text(kDepthX, 3, words, kLarge, game.IsInSeam() ? kHp : kAccent, true);
    // The heart shards carried: four slots, once the first is found.
    if (game.GetShards() > 0)
    {
        for (int i = 0; i < Lore::kShards; ++i)
        {
            const int x = kDepthX + 40 + i * 9;
            const bool have = i < game.GetShards();
            SmoothText::Fill(dst, stride, firstRow, rowCount, clipLeft, clipRight, x, 12, x + 7, 21, 2,
                             have ? kHp : kTrack);
            if (have)
            {
                SmoothText::Fill(dst, stride, firstRow, rowCount, clipLeft, clipRight, x + 1, 13, x + 3, 15, 1,
                                 SmoothText::Rgb(255, 200, 210));
            }
        }
    }
    const int zone = game.GetZone();
    const int inside = game.GetInside();
    const bool village = game.IsInVillage();
    const bool seam = game.IsInSeam();
    std::string_view first = kZoneLines[zone][0];
    if (village && inside < 0)
    {
        first = "LAST";
    }
    else if (village || seam)
    {
        first = "THE";
    }
    std::string_view second = kZoneLines[zone][1];
    if (inside >= 0)
    {
        second = kBuildingNames[inside];
    }
    else if (village)
    {
        second = "HEARTH";
    }
    else if (seam)
    {
        second = "SEAM";
    }
    text(kDepthX, 34, first, kSmall, kDim);
    text(kDepthX, 50, second, kSmall, kDim);
}

}
