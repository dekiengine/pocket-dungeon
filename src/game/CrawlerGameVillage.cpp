// Home: what a fall or the way back brings home, the village and its buildings'
// insides, their keepers and the upgrades.

#include "game/CrawlerGame.h"

#include "game/GameData.h"
#include "world/Contracts.h"
#include "world/Village.h"

#include <algorithm>
#include <array>
#include <cstddef>

namespace Dungeon
{

using namespace GameData;

namespace
{

// A line of the death report, put together from `parts` as Compose does.
template <std::size_t Size, typename... Parts>
void WriteLine(char (&line)[Size], const Parts&... parts)
{
    FixedString<Size> text;
    text.Compose(parts...);
    std::copy_n(text.CStr(), text.Length() + 1, line);
}

}

void CrawlerGame::RecordDeath()
{
    m_DeathRecorded = true;
    ++m_Legend.deaths;
    // The bank keeps part of the gold; the ghost holds the rest. The
    // materials always make it home.
    const int kept = m_Gold * Village::KeptOnDeath(m_Legend.buildings[static_cast<int>(Village::Building::Bank)]) / 100;
    m_Legend.bank += kept;
    m_Legend.ghostDepth = m_InSeam ? 0 : m_Depth;
    m_Legend.ghostGold = m_Gold - kept;
    m_DeathReport = DeathReport{};
    m_DeathReport.depth = m_Legend.ghostDepth;
    m_DeathReport.keptGold = kept;
    m_DeathReport.echoGold = m_Gold - kept;
    for (int m : m_Materials)
    {
        m_DeathReport.materials += m;
    }
    BankMaterials();
    // What the run opened, and what to work toward now.
    m_DeathReport.record = !m_InSeam && m_Depth > m_RecordBefore;
    m_DeathReport.unlocked = UnlockedBetween(m_RecordBefore, m_Deepest);
    FillGoal(m_DeathReport);
    ++m_LegendVersion;
}

void CrawlerGame::FillGoal(DeathReport& report) const
{
    // The building nearest its next level: how much of its gold and its
    // material is in already, each counted up to all of it.
    int best = -1;
    int bestScore = -1;
    for (int b = 0; b < Village::kBuildings; ++b)
    {
        const int next = m_Legend.buildings[b] + 1;
        const int boss = Village::BossNeeded(b, next);
        if (next > Village::kMaxLevel || (boss != 0 && (m_Legend.bosses & boss) == 0))
        {
            continue;
        }
        const Village::Cost cost = Village::UpgradeCost(b, next);
        const int gold = std::min(m_Legend.bank, cost.gold);
        const int have = std::min(m_Legend.materials[cost.material], cost.amount);
        const int score = gold * 100 / std::max(cost.gold, 1) + have * 100 / std::max(cost.amount, 1);
        if (score > bestScore)
        {
            bestScore = score;
            best = b;
        }
    }
    report.goal[0][0] = 0;
    report.goal[1][0] = 0;
    report.goalReady = false;
    if (best < 0)
    {
        return;
    }
    const int next = m_Legend.buildings[best] + 1;
    const Village::Cost cost = Village::UpgradeCost(best, next);
    const char* material = Village::MaterialName(cost.material);
    const char* building = Village::BuildingName(best);
    if (bestScore >= 200)
    {
        report.goalReady = true;
        WriteLine(report.goal[0], "The ", building, next == 1 ? " can be built now." : " can grow now.");
        return;
    }
    WriteLine(report.goal[0], "The ", building, " needs ", cost.gold, " gold and ", cost.amount, " ", material, ".");
    WriteLine(report.goal[1], "The village has ", m_Legend.bank, " gold and ", m_Legend.materials[cost.material], " ",
              material, ".");
}

void CrawlerGame::BankMaterials()
{
    for (int m = 0; m < Village::kMaterials; ++m)
    {
        m_Legend.materials[m] += m_Materials[m];
        m_Materials[m] = 0;
    }
}

void CrawlerGame::EnterVillage()
{
    m_InVillage = true;
    m_Inside = -1;
    m_InSeam = false;
    m_Depth = 1;
    Village::BuildMap(m_Map);
    m_Hero = Village::StartCell();
    m_HeroFrom = m_Hero;
    m_Facing = Village::StartFacing();
    m_FacingFrom = m_Facing;
    m_GlideMs = 0;
    m_KnowsSecrets = false;
    m_FallPending = false;
    m_Menu = Menu::None;
    m_EchoOnFloor = -1;
    m_ShardHere = false;
    m_WallBlows = 0;
    m_GoodsCount = 0;
    ClearPlace();
    // Two barrels by the tavern.
    for (int i = 0; i < 2; ++i)
    {
        Prop& barrel = m_Props[i];
        barrel.at = Village::BarrelCell(i);
        // the mossy halls' barrel
        barrel.kind = kAleBarrel;
        barrel.facing = 1;
        barrel.present = true;
        SetUpProp(barrel);
    }
    // The villagers.
    for (int v = 0; v < Village::kVillagers; ++v)
    {
        Feature& f = m_Features[1 + v];
        f.kind = v == 0 ? FeatureKind::Granny : FeatureKind::Kid;
        f.at = Village::VillagerCell(v);
        f.present = true;
    }
    // What stands about only to look at: a brazier, crates.
    for (int i = 0; i < Village::kDressings; ++i)
    {
        const Village::Furnishing dressing = Village::Dressing(i);
        Prop& prop = m_Props[3 + Village::kStones + i];
        prop.at = dressing.at;
        prop.kind = dressing.prop;
        prop.fixed = true;
        prop.facing = dressing.facing;
        prop.present = true;
    }
    // The notice board, across the square from where a visit starts.
    Feature& board = m_Features[2 + Village::kVillagers];
    board.kind = FeatureKind::Board;
    board.at = Village::BoardCell();
    board.present = true;
    // The man at the alley's dead end.
    Feature& fence = m_Features[1 + Village::kVillagers];
    fence.kind = FeatureKind::Fence;
    fence.at = Village::FenceCell();
    fence.present = true;
    // The yard past him: the stones, and the candles someone keeps lit.
    for (int i = 0; i <= Village::kStones; ++i)
    {
        Prop& prop = m_Props[2 + i];
        prop.at = i < Village::kStones ? Village::StoneCell(i) : Village::CandlesCell();
        prop.kind = static_cast<uint8_t>(i < Village::kStones ? kGravestone : kShrine);
        prop.fixed = true;
        prop.facing = i < Village::kStones ? 1 : 2;
        prop.present = true;
    }
    // The lift's platform shows its rune once it is built.
    if (m_Legend.buildings[static_cast<int>(Village::Building::Lift)] > 0)
    {
        m_Map.SetLook(Village::LiftCell(), FloorLook::Rune);
    }
    // Daylight: no torches, but for the lantern over the man in the alley.
    Torch& lantern = m_Torches[0];
    lantern.x = Centre(Village::FenceCell().x);
    lantern.y = Centre(Village::FenceCell().y) - kFixOne * 40 / 100;
    // out from the wall north of him
    lantern.facing = 1;
    lantern.present = true;
    m_Map.RevealAll();
    m_Map.ComputeView(m_Hero, kSightTiles);
}

void CrawlerGame::ClearPlace()
{
    m_Monsters.fill(Monster{});
    m_Items.fill(Item{});
    m_Features.fill(Feature{});
    m_Props.fill(Prop{});
    m_Torches.fill(Torch{});
    m_Traps = {};
}

void CrawlerGame::EnterBuilding(int building)
{
    m_Inside = building;
    Village::BuildInterior(m_Map);
    m_Hero = Village::InteriorStart();
    m_HeroFrom = m_Hero;
    m_Facing = Village::InteriorFacing();
    m_FacingFrom = m_Facing;
    m_GlideMs = 0;
    m_Menu = Menu::None;
    ClearPlace();
    Feature& keeper = m_Features[0];
    keeper.kind = FeatureKind::Keeper;
    keeper.at = Village::KeeperCell();
    keeper.present = true;
    const Village::Furnishing* furnishings = nullptr;
    const int count = Village::Furnish(building, furnishings);
    for (int i = 0; i < count && i < kMaxProps; ++i)
    {
        Prop& prop = m_Props[i];
        prop.at = furnishings[i].at;
        prop.kind = furnishings[i].prop;
        prop.fixed = true;
        prop.facing = furnishings[i].facing;
        prop.present = true;
    }
    // A torch on each side wall, the near half of the room.
    static constexpr std::array<Cell, 2> kTorchCells = { { { 9, 11 }, { 13, 11 } } };
    for (int i = 0; i < 2; ++i)
    {
        // west, then east
        const int toWall = i == 0 ? 2 : 0;
        Torch& t = m_Torches[i];
        t.x = Centre(kTorchCells[i].x) + (toWall == 0 ? 1 : -1) * (kFixOne * 40 / 100);
        t.y = Centre(kTorchCells[i].y);
        // out from its wall
        t.facing = static_cast<uint8_t>((toWall + 2) & 3);
        t.present = true;
    }
    m_Map.RevealAll();
    m_Map.ComputeView(m_Hero, kSightTiles);
    ++m_Version;
}

void CrawlerGame::LeaveBuilding()
{
    const int building = m_Inside;
    EnterVillage();
    m_Hero = Village::OutsideCell(building);
    m_HeroFrom = m_Hero;
    m_Facing = Village::OutsideFacing(building);
    m_FacingFrom = m_Facing;
    m_Map.ComputeView(m_Hero, kSightTiles);
    ++m_Version;
}

void CrawlerGame::TalkToVillager(int villager)
{
    // Hilde has something to ask; Leif says what the town
    // says; otherwise their lines, in turn.
    const char* gossip = villager == 1 ? Gossip() : nullptr;
    const int talks = m_Talks[villager]++;
    if (gossip)
    {
        Speak(gossip);
    }
    else if (villager != 0 || !TalkOfContract(static_cast<int>(Contracts::Giver::Hilde), talks % 3 == 1))
    {
        Speak(Village::VillagerLine(villager, talks));
    }
}

void CrawlerGame::TalkToKeeper()
{
    // What they have to ask or to pay comes first; then, with enough for
    // it, the next level is built; otherwise a reminder of what was asked,
    // or a chat.
    const int building = m_Inside;
    const int level = m_Legend.buildings[building];
    if (TalkOfContract(building, false))
    {
        return;
    }
    if (level < Village::kMaxLevel && Village::BossNeeded(building, level + 1) == 0)
    {
        const Village::Cost cost = Village::UpgradeCost(building, level + 1);
        if (m_Legend.bank >= cost.gold && m_Legend.materials[cost.material] >= cost.amount)
        {
            TryUpgrade(building);
            return;
        }
    }
    const int talks = m_KeeperTalks[building]++;
    if (!TalkOfContract(building, talks % 3 == 0))
    {
        Speak(Village::KeeperLine(building, talks));
    }
}

void CrawlerGame::ReturnHome()
{
    Sound(Cue::Home);
    // Everything comes home: the gold to the bank, the materials to the
    // store.
    const int gold = m_Gold;
    int materials = 0;
    for (int m : m_Materials)
    {
        materials += m;
    }
    m_Legend.bank += m_Gold;
    BankMaterials();
    ++m_LegendVersion;
    // Three glowcaps carried home whole: Ingrid's contract.
    const bool herbs = Carried(ItemKind::Glowcap) >= Contracts::kGlowcaps;
    GoHome(NextSeed(m_Seed));
    FixedString<kMessageLength> text;
    Say(text.Compose("Home. ", gold, " gold and ", materials, " materials go to the village."));
    if (herbs)
    {
        ContractFound(static_cast<int>(Contracts::Id::Herb));
        ShowContractNews();
    }
    // A record that opened something says so.
    if (const char* news = UnlockedBetween(m_RecordBefore, m_Deepest))
    {
        Say(news);
    }
}

void CrawlerGame::TryUpgrade(int building)
{
    uint8_t& level = m_Legend.buildings[building];
    const char* name = Village::BuildingName(building);
    FixedString<kMessageLength> text;
    if (level >= Village::kMaxLevel)
    {
        Say(text.Compose("The ", name, " is as grand as it gets."));
        return;
    }
    const int next = level + 1;
    const Village::Cost cost = Village::UpgradeCost(building, next);
    const int boss = Village::BossNeeded(building, next);
    if (boss != 0 && (m_Legend.bosses & boss) == 0)
    {
        static constexpr std::array kBosses = { "gilded maw", "carrion king", "threefold wyrm" };
        const int which = boss == 1 ? 0 : (boss == 2 ? 1 : 2);
        Say(text.Compose("Too dangerous down there. Beat the ", kBosses[which], " first."));
        return;
    }
    if (m_Legend.bank < cost.gold || m_Legend.materials[cost.material] < cost.amount)
    {
        Say(text.Compose("Needs ", cost.gold, " gold and ", cost.amount, " ", Village::MaterialName(cost.material),
                         ". You have ", m_Legend.bank, " and ", m_Legend.materials[cost.material], "."));
        return;
    }
    m_Legend.bank -= cost.gold;
    m_Legend.materials[cost.material] -= cost.amount;
    level = static_cast<uint8_t>(next);
    ++m_LegendVersion;
    ++m_Version;
    if (building == static_cast<int>(Village::Building::Lift))
    {
        m_Map.SetLook(Village::LiftCell(), FloorLook::Rune);
    }
    Say(text.Compose("The ", name, next == 1 ? " is built! " : " grows! ", Village::Effect(building, next), "."));
}
}
