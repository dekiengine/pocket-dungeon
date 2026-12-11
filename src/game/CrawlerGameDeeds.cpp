// What can be done with the things standing about. Each offers a choice or
// two (drink from the barrel or smash it, knock on the coffin or open it):
// which ones are still open, the menu that offers them, and what each does.

#include "game/CrawlerGame.h"

#include "common/FixedString.h"
#include "world/Contracts.h"
#include "game/GameData.h"
#include "world/Village.h"

#include <algorithm>
#include <array>
#include <optional>

namespace Dungeon
{

using namespace GameData;

namespace
{

// What becomes of a choice once taken: still there (it failed, or can be
// done again), used up, or the whole thing used up with it.
enum class After : uint8_t
{
    Kept,
    Done,
    All,
};

// an empty place on a weapon rack
constexpr uint8_t kNoWeapon = 15;
// The names the hero knows: Puddle's, Halvard's and Sigrun's.
constexpr int kKnownNames = 3;
constexpr int kMostTipsy = 30;

uint8_t PickRackWeapons(const CrawlerGame& game, Random& random)
{
    // Two weapons the hero could use and does not hold, one to a side.
    std::array<uint8_t, kWeapons> found{};
    int count = 0;
    for (int w = 0; w < kWeapons; ++w)
    {
        if (w != static_cast<int>(game.GetWeapon()) && game.IsWeaponUnlocked(static_cast<Weapon>(w)))
        {
            found[count++] = static_cast<uint8_t>(w);
        }
    }
    const int first = count > 0 ? random.Range(0, count - 1) : -1;
    const int second = count > 1 ? (first + random.Range(1, count - 1)) % count : -1;
    return static_cast<uint8_t>((first >= 0 ? found[first] : kNoWeapon) |
                                ((second >= 0 ? found[second] : kNoWeapon) << 4));
}

// What it sounds like, where the game's changes would not say.
std::optional<Cue> DeedSound(Deed deed)
{
    switch (deed)
    {
        case Deed::Drink:
        case Deed::DrinkDeep:
        case Deed::Wash:
        case Deed::FillSkin: return Cue::Drink;
        case Deed::EatBerries:
        case Deed::EatMushroom:
        case Deed::Cook:
        case Deed::FeedCage: return Cue::Eat;
        case Deed::Pray:
        case Deed::Bow:
        case Deed::TouchCrystal:
        case Deed::PrayStone:
        case Deed::GiveName:
        case Deed::ReadStone: return Cue::Pray;
        case Deed::Dig:
        case Deed::DigBasket:
        case Deed::SearchCart:
        case Deed::BreakCrystal: return Cue::Dig;
        case Deed::PickLock:
        case Deed::ForceLock:
        case Deed::OpenChest:
        case Deed::OpenCoffin:
        case Deed::OpenCage:
        case Deed::PryGem: return Cue::Lock;
        case Deed::Sharpen:
        case Deed::MendArmour: return Cue::Sharpen;
        case Deed::Warm:
        case Deed::Sleep: return Cue::Heal;
        default: return std::nullopt;
    }
}

Reveal DeedReveal(Deed deed)
{
    switch (deed)
    {
        case Deed::Search:
        case Deed::OpenCoffin:
        case Deed::Knock:
        case Deed::OpenChest:
        case Deed::PickLock:
        case Deed::ForceLock:
        case Deed::ReachIn:
        case Deed::ReachForPearl:
        case Deed::Dig:
        case Deed::DigBasket:
        case Deed::SearchCart:
        case Deed::SearchShelf:
        case Deed::SearchCamp:
        case Deed::OpenCage:
        case Deed::LookMirror:
        case Deed::DrinkDeep:
        case Deed::EatMushroom: return Reveal::Opened;
        case Deed::Smash:
        case Deed::BreakCrystal:
        case Deed::BreakMirror: return Reveal::Blow;
        default: return Reveal::Now;
    }
}

}

void CrawlerGame::SetUpProp(Prop& prop)
{
    prop.done = 0;
    prop.state = 0;
    switch (PropIndex(prop))
    {
        // gulps
        case kAleBarrel: prop.state = 3; break;
        // someone is in
        case kCoffin: prop.state = m_Depth > 1 && m_Random.Chance(35) ? 1 : 0; break;
        case kWeaponRack: prop.state = PickRackWeapons(*this, m_Random); break;
        // fish to take
        case kFishBasket: prop.state = 2; break;
        // it bites
        case kCage: prop.state = m_Depth > 1 && m_Random.Chance(30) ? 1 : 0; break;
        // it is no chest
        case kOldChest: prop.state = m_Depth > 1 && m_Random.Chance(30) ? 1 : 0; break;
        default: break;
    }
}

Deed CrawlerGame::PropDeed(const Prop& prop, int choice) const
{
    if (!prop.present || prop.fixed || choice < 0 || choice >= kThingDeeds || (prop.done & (1u << choice)) != 0)
    {
        return Deed::None;
    }
    const Deed deed = kPropInfo[PropIndex(prop)].deeds[choice];
    // The tavern's barrels are Barley's: no smashing those.
    if (deed == Deed::Smash && m_InVillage)
    {
        return Deed::None;
    }
    if (deed == Deed::TakeSecond && (prop.state >> 4) >= kWeapons)
    {
        return Deed::None;
    }
    return deed;
}

bool CrawlerGame::HasDeeds(const Prop& prop) const
{
    for (int choice = 0; choice < kThingDeeds; ++choice)
    {
        if (PropDeed(prop, choice) != Deed::None)
        {
            return true;
        }
    }
    return false;
}

Deed CrawlerGame::ThingDeed(int choice) const
{
    if (m_ThingProp >= 0)
    {
        return PropDeed(m_Props[m_ThingProp], choice);
    }
    if (m_ThingFeature >= 0 && m_Features[m_ThingFeature].kind == FeatureKind::Shrine)
    {
        // A stone listener: a prayer (once), a name it has not heard, and
        // with a piece of the heart in hand the name cut into it.
        const bool can = choice == 0 ? !m_Features[m_ThingFeature].used : choice == 1 ? NextName() >= 0 : m_Shards > 0;
        static constexpr std::array<Deed, kThingDeeds> kDeeds = { Deed::PrayStone, Deed::GiveName,
                                                                  Deed::SayHeartName };
        return can ? kDeeds[choice] : Deed::None;
    }
    if (m_ThingFeature >= 0 && !m_Features[m_ThingFeature].used)
    {
        return choice == 0 ? Deed::DrinkDeep : choice == 1 ? Deed::Wash : Deed::FillSkin;
    }
    if (m_ThingItem >= 0 && choice < 2)
    {
        return choice == 0 ? Deed::Eat : Deed::Throw;
    }
    return Deed::None;
}

const char* CrawlerGame::GetThingName() const
{
    const bool stone = m_ThingFeature >= 0 && m_Features[m_ThingFeature].kind == FeatureKind::Shrine;
    return m_ThingProp >= 0   ? kPropInfo[PropIndex(m_Props[m_ThingProp])].name
           : m_ThingItem >= 0 ? ItemName(static_cast<ItemKind>(m_ThingItem))
           : stone            ? kStoneName
                              : kFountainName;
}

const char* CrawlerGame::GetThingAbout() const
{
    const bool stone = m_ThingFeature >= 0 && m_Features[m_ThingFeature].kind == FeatureKind::Shrine;
    return m_ThingProp >= 0   ? kPropInfo[PropIndex(m_Props[m_ThingProp])].about
           : m_ThingItem >= 0 ? ItemHelp(static_cast<ItemKind>(m_ThingItem))
           : stone            ? kStoneAbout
                              : kFountainAbout;
}

const char* CrawlerGame::DeedHint(const MenuEntry& entry) const
{
    switch (entry.deed)
    {
        case Deed::TakeFirst:
        case Deed::TakeSecond: return ItemHelp(entry.item);
        case Deed::PickLock:
            if (entry.count == 0)
            {
                return "You have no lockpick.";
            }
            break;
        case Deed::Cook:
            if (entry.count == 0)
            {
                return "You have nothing to cook.";
            }
            break;
        case Deed::FeedCage:
            if (entry.count == 0)
            {
                return "You have nothing it would eat.";
            }
            break;
        case Deed::FillSkin:
            if (entry.count == 0)
            {
                return "You can carry no more water.";
            }
            break;
        case Deed::SayHeartName:
            if (entry.count == 0)
            {
                return "The heart is not whole. Four pieces.";
            }
            break;
        default: break;
    }
    return kDeedInfo[static_cast<int>(entry.deed)].hint;
}

void CrawlerGame::UseProp(int index)
{
    const Prop& prop = m_Props[index];
    if (prop.fixed)
    {
        // A stone in the village's yard is read; any other furnishing is
        // only to look at.
        for (int stone = 0; stone < Village::kStones && m_InVillage && m_Inside < 0; ++stone)
        {
            if (Village::StoneCell(stone) == prop.at)
            {
                m_Gained = -1;
                Sound(Cue::Pray);
                // Astrid's, once her doll is home.
                const bool doll = stone == 2 && Contracts::IsKept(m_Legend, Contracts::Id::Doll);
                Say(doll ? "\"Astrid, six.\" A rag doll sits against the stone." : Village::StoneLine(stone));
                ShowResult(Reveal::Now);
                return;
            }
        }
        Say(kPropInfo[PropIndex(prop)].about);
        return;
    }
    if (!HasDeeds(prop))
    {
        Say(kNothingMore);
        return;
    }
    m_ThingProp = index;
    m_ThingFeature = -1;
    m_ThingItem = -1;
    OpenMenu(Menu::Thing);
}

int CrawlerGame::NextName() const
{
    for (int name = 0; name < kKnownNames; ++name)
    {
        if ((m_WordsUsed & (1u << name)) == 0)
        {
            return name;
        }
    }
    return Lore::CountBits(m_Legend.ducks) >= Lore::kDucks ? 3 : -1;
}

void CrawlerGame::UseShrine(int feature)
{
    m_ThingProp = -1;
    m_ThingFeature = feature;
    m_ThingItem = -1;
    if (ThingDeed(0) == Deed::None && ThingDeed(1) == Deed::None && ThingDeed(2) == Deed::None)
    {
        Say(kNothingMore);
        return;
    }
    OpenMenu(Menu::Thing);
}

void CrawlerGame::UseFountain(int feature)
{
    if (m_Features[feature].used)
    {
        Say("The basin is dry.");
        return;
    }
    m_ThingProp = -1;
    m_ThingFeature = feature;
    m_ThingItem = -1;
    OpenMenu(Menu::Thing);
}

void CrawlerGame::UseFood(ItemKind kind)
{
    m_ThingProp = -1;
    m_ThingFeature = -1;
    m_ThingItem = static_cast<int>(kind);
    OpenMenu(Menu::Thing);
}

void CrawlerGame::ThrowFood(ItemKind kind)
{
    // To the first thing in line, a few tiles off: it eats, and is busy.
    constexpr int kReach = 5;
    constexpr int kBusy = 4;
    FixedString<kMessageLength> text;
    for (int i = 1; i <= kReach; ++i)
    {
        const Cell c = Ahead(m_Hero, m_Facing, i);
        if (!m_Map.IsWalkable(c) || PropAt(c) >= 0 || FeatureAt(c) >= 0)
        {
            break;
        }
        const int index = MonsterAt(c);
        if (index < 0)
        {
            continue;
        }
        Monster& m = m_Monsters[index];
        const char* name = StatsOf(m.kind).name;
        if (m.kind >= MonsterKind::Mimic)
        {
            // The big ones, and the dead, are not hungry for that.
            text.Compose("The ", name, " does not even look at it.");
            Say(text.CStr());
            return;
        }
        --m_Bag[static_cast<int>(kind)];
        m.frozen = std::max(m.frozen, kBusy);
        text.Compose("The ", name, " falls on it, and forgets you a while.");
        Say(text.CStr());
        TurnEnds();
        return;
    }
    Say("Nothing out there to throw it to.");
}

void CrawlerGame::EatGlowcap()
{
    FixedString<kMessageLength> text;
    const int roll = m_Random.Range(0, 99);
    if (roll < 15)
    {
        m_Map.RevealAll();
        m_KnowsSecrets = true;
        Say("The dark thins. You see the whole floor, and what it hides.");
    }
    else if (roll < 45)
    {
        m_Mp = std::min(m_Mp + 4, m_MaxMp);
        text.Compose("Your teeth buzz. MP ", m_Mp, ".");
        Say(text.CStr());
    }
    else if (roll < 75)
    {
        m_Hp = std::min(m_Hp + 6, m_MaxHp);
        text.Compose("Earthy, and good. HP ", m_Hp, ".");
        Say(text.CStr());
    }
    else
    {
        m_Hp = std::max(m_Hp - 3, 1);
        text.Compose("Bitter. Your stomach turns. HP ", m_Hp, ".");
        Say(text.CStr());
    }
}

void CrawlerGame::FillThingMenu()
{
    static constexpr std::array<const char*, kWeapons> kTake = { "Take the sword", "Take the axe", "Take the spear",
                                                                 "Take the dagger", "Take the hammer" };
    for (int choice = 0; choice < kThingDeeds && m_MenuCount < kMaxMenu; ++choice)
    {
        const Deed deed = ThingDeed(choice);
        if (deed == Deed::None)
        {
            continue;
        }
        MenuEntry& e = m_MenuEntries[m_MenuCount++];
        e = MenuEntry{};
        e.deed = deed;
        e.price = choice;
        // it can be done
        e.count = 1;
        e.label = kDeedInfo[static_cast<int>(deed)].label;
        if (deed == Deed::TakeFirst || deed == Deed::TakeSecond)
        {
            const uint8_t state = m_Props[m_ThingProp].state;
            const int weapon = deed == Deed::TakeFirst ? state & 15 : state >> 4;
            e.item = weapon < kWeapons ? WeaponItem(static_cast<Weapon>(weapon)) : ItemKind::Sword;
            e.label = weapon < kWeapons ? kTake[weapon] : "Take the whetstone";
        }
        else if (deed == Deed::PickLock)
        {
            e.count = m_Bag[static_cast<int>(ItemKind::Lockpick)] > 0 ? 1 : 0;
        }
        else if (deed == Deed::Cook)
        {
            e.count = Carried(ItemKind::Snack) + Carried(ItemKind::Fish) + Carried(ItemKind::Glowcap) > 0 ? 1 : 0;
        }
        else if (deed == Deed::FeedCage)
        {
            e.count = Carried(ItemKind::Snack) + Carried(ItemKind::Fish) > 0 ? 1 : 0;
        }
        else if (deed == Deed::FillSkin)
        {
            e.count = Carried(ItemKind::Water) < kMaxCarried ? 1 : 0;
        }
        else if (deed == Deed::SayHeartName)
        {
            // the heart must be whole
            e.count = m_Shards >= Lore::kShards ? 1 : 0;
        }
        else if (deed == Deed::Eat || deed == Deed::Throw)
        {
            e.item = static_cast<ItemKind>(m_ThingItem);
        }
    }
}

void CrawlerGame::LootContainer(const char* from, const char* empty)
{
    const int roll = m_Random.Range(0, 99);
    if (roll < 40)
    {
        Gain(ItemKind::Gold, from);
    }
    else if (roll < 55)
    {
        Gain(PickLoot(true), from);
    }
    else if (roll < 65)
    {
        Gain(static_cast<ItemKind>(static_cast<int>(ItemKind::Moss) + GetZone()), from);
    }
    else if (roll < 73)
    {
        Carry(ItemKind::Snack, 1, from);
    }
    else if (roll < 77)
    {
        Carry(ItemKind::Key, 1, from);
    }
    else
    {
        Say(empty);
    }
}

void CrawlerGame::BreakProp(Prop& prop)
{
    // It goes to pieces and the tile is free; what was in it is yours.
    const int kind = PropIndex(prop);
    AddBreak(prop.at, kind);
    prop.present = false;
    m_SwingMs = kSwingMs;
    if (kind == kAleBarrel)
    {
        LootContainer("The staves burst. ", "The staves burst. Ale, and nothing else.");
    }
    else if (kind == kPots)
    {
        LootContainer("It shatters. ", "It shatters. Shards, and old air.");
    }
    else
    {
        LootContainer("The wood gives. ", "The wood gives. Straw. Only straw.");
    }
    m_Map.ComputeDistances(m_Hero);
    ++m_Version;
}

void CrawlerGame::DoDeed(const MenuEntry& entry)
{
    m_Gained = -1;
    if (const std::optional<Cue> cue = DeedSound(entry.deed))
    {
        Sound(*cue);
    }
    DoDeedNow(entry);
    // What a contract asked for turns up where it was said to be: the doll
    // in the Ossuary's coffins and bones (not always the first), the hammer
    // by an anvil in the Foundry.
    if (!m_InVillage && GetZone() == 1 && (entry.deed == Deed::OpenCoffin || entry.deed == Deed::Search) &&
        Contracts::GetState(m_Legend, Contracts::Id::Doll) == Contracts::State::Taken && m_Random.Chance(50))
    {
        ContractFound(static_cast<int>(Contracts::Id::Doll));
    }
    if (!m_InVillage && GetZone() == 3 && (entry.deed == Deed::Sharpen || entry.deed == Deed::MendArmour))
    {
        ContractFound(static_cast<int>(Contracts::Id::Hammer));
    }
    if (ShowContractNews())
    {
        return;
    }
    // What it did is shown, not only said: as a shape first when something
    // shut was opened or reached into, after the blow when something was
    // broken. Food out of the bag is eaten in passing.
    if (m_Menu != Menu::None || IsDead() || entry.deed == Deed::Eat || entry.deed == Deed::Throw)
    {
        return;
    }
    ShowResult(DeedReveal(entry.deed));
}

bool CrawlerGame::LooksSpent(const Prop& prop) const
{
    if (!prop.present || prop.fixed)
    {
        return false;
    }
    switch (PropIndex(prop))
    {
        // it only looks like a barrel either way
        case kAleBarrel: return false;
        // the fish are gone
        case kFishBasket: return prop.state == 0;
        // the gem is out of its eye
        case kSentinel: return (prop.state & 1) != 0;
        default: return !HasDeeds(prop);
    }
}

void CrawlerGame::DoDeedNow(const MenuEntry& entry)
{
    Prop* prop = m_ThingProp >= 0 ? &m_Props[m_ThingProp] : nullptr;
    Feature* feature = m_ThingFeature >= 0 ? &m_Features[m_ThingFeature] : nullptr;
    const Cell at = prop ? prop->at : feature ? feature->at : m_Hero;
    FixedString<kMessageLength> text;
    const auto heal = [this](int amount) { m_Hp = std::min(m_Hp + amount, m_MaxHp); };
    const auto mana = [this](int amount) { m_Mp = std::min(m_Mp + amount, m_MaxMp); };
    const auto hurt = [this](int amount) { m_Hp = std::max(m_Hp - amount, 1); };
    // Something comes out beside the thing: which monster, or null.
    const auto wake = [this, at]() -> Monster*
    {
        for (int f = 0; f < 4; ++f)
        {
            const Cell c = Ahead(at, f, 1);
            if (c != m_Hero && IsFree(c) && PlaceMonster(PickKind(), c))
            {
                return &m_Monsters[MonsterAt(c)];
            }
        }
        return nullptr;
    };
    After after = After::Done;
    switch (entry.deed)
    {
        case Deed::Search:
            SearchProp(*prop, GetThingName());
            after = After::All;
            break;
        case Deed::Drink:
            heal(4);
            m_Tipsy = std::min(m_Tipsy + 10, kMostTipsy);
            prop->state = static_cast<uint8_t>(std::max(prop->state - 1, 0));
            if (prop->state > 0)
            {
                text.Compose("Thick and bitter. HP ", m_Hp, ". The floor tilts a little.");
            }
            else
            {
                text.Compose("The last of it. HP ", m_Hp, ". The barrel rings hollow.");
            }
            Say(text.CStr());
            after = prop->state > 0 ? After::Kept : After::Done;
            break;
        case Deed::Smash: BreakProp(*prop); return;
        case Deed::EatBerries:
            if (m_Random.Chance(80))
            {
                heal(6);
                text.Compose("Sweet, then sharp. HP ", m_Hp, ".");
            }
            else
            {
                heal(2);
                text.Compose("Sour enough to cross your eyes. HP ", m_Hp, ".");
            }
            Say(text.CStr());
            after = After::All;
            break;
        case Deed::PickBerries:
            after = Carry(ItemKind::Snack, 1, "A handful of berries. ") ? After::All : After::Kept;
            break;
        case Deed::Pray:
            m_Mp = m_MaxMp;
            Say("You kneel. The flames lean toward you. MP full.");
            break;
        case Deed::TakeOfferings:
        {
            const int found = m_Random.Range(6, 12) * m_Depth;
            m_Gold += found;
            const Monster* woken = m_Random.Chance(50) ? wake() : nullptr;
            if (woken)
            {
                text.Compose(found, " gold. The dead do mind: a ", StatsOf(woken->kind).name, "!");
            }
            else
            {
                text.Compose(found, " gold. The candles gutter. Nothing comes.");
            }
            Say(text.CStr());
            break;
        }
        case Deed::OpenCoffin:
        {
            const Monster* inside = prop->state != 0 ? wake() : nullptr;
            prop->state = 0;
            if (inside)
            {
                // What it lay on is still in there, for after.
                text.Compose("The lid grinds aside. A ", StatsOf(inside->kind).name, " sits up.");
                Say(text.CStr());
                after = After::Kept;
                break;
            }
            Gain(PickLoot(true), "Under the shroud: ");
            after = After::All;
            break;
        }
        case Deed::Knock:
            Say(prop->state != 0 ? "You knock. Something inside knocks back." : "You knock. Nothing. Only dust.");
            break;
        case Deed::TouchCrystal:
            mana(6);
            text.Compose("Cold runs up your arm and stays. MP ", m_Mp, ".");
            Say(text.CStr());
            after = After::All;
            break;
        case Deed::BreakCrystal:
            m_SwingMs = kSwingMs;
            AddBreak(at, PropIndex(*prop));
            if (m_Random.Chance(50))
            {
                after = Carry(ItemKind::Gem, 1, "It cracks clean. ") ? After::All : After::Kept;
            }
            else
            {
                Say("It breaks into glitter. Nothing to carry.");
                after = After::All;
            }
            break;
        case Deed::EatMushroom:
            EatGlowcap();
            after = After::All;
            break;
        case Deed::PickMushrooms:
            after = Carry(ItemKind::Glowcap, 1, "Cut at the stem. ") ? After::All : After::Kept;
            break;
        case Deed::ReachForPearl:
            // A dagger's thin blade holds the shell open.
            if (m_Random.Chance(m_Weapon == Weapon::Dagger ? 75 : 55))
            {
                after = Carry(ItemKind::Pearl, 1, "Your fingers close on it. ") ? After::All : After::Kept;
            }
            else
            {
                hurt(3);
                text.Compose("It snaps shut on your wrist. HP ", m_Hp, ".");
                Say(text.CStr());
                after = After::Kept;
            }
            break;
        case Deed::Sharpen:
            ++m_Attack;
            text.Compose("Sparks, then a clean edge. Atk ", m_Attack, ".");
            Say(text.CStr());
            after = After::All;
            break;
        case Deed::MendArmour:
            ++m_Defense;
            text.Compose("You beat the dents flat. Def ", m_Defense, ".");
            Say(text.CStr());
            after = After::All;
            break;
        case Deed::Warm:
            heal(8);
            text.Compose("The heat gets into your bones. HP ", m_Hp, ".");
            Say(text.CStr());
            break;
        case Deed::Cook:
        {
            // As often as there is something to cook: a fish first, then a
            // glowcap (a stew that fills MP too), then a snack.
            after = After::Kept;
            const ItemKind food = Carried(ItemKind::Fish) > 0      ? ItemKind::Fish
                                  : Carried(ItemKind::Glowcap) > 0 ? ItemKind::Glowcap
                                                                   : ItemKind::Snack;
            if (Carried(food) <= 0)
            {
                Say("Nothing to cook. The coals wait.");
                break;
            }
            --m_Bag[static_cast<int>(food)];
            m_Hp = m_MaxHp;
            if (food == ItemKind::Glowcap)
            {
                m_Mp = m_MaxMp;
                Say("It stews down blue, and safe. HP and MP full.");
                break;
            }
            text.Compose(food == ItemKind::Fish ? "The skin crackles. A real meal. HP "
                                                : "It spits and browns. A real meal. HP ",
                         m_Hp, ".");
            Say(text.CStr());
            break;
        }
        case Deed::TakeFirst:
        case Deed::TakeSecond:
            if (IsWeaponItem(entry.item))
            {
                after = Carry(entry.item, 1, "Off the rack: ") ? After::All : After::Kept;
            }
            else
            {
                // a whetstone
                Gain(entry.item, "Off the rack: ");
                after = After::All;
            }
            break;
        case Deed::Read: ReadBook(); break;
        case Deed::SearchShelf:
        {
            const int roll = m_Random.Range(0, 99);
            if (roll < 30)
            {
                Carry(ItemKind::Key, 1, "Behind the books: ");
            }
            else if (roll < 55)
            {
                Carry(ItemKind::Lockpick, 1, "Behind the books: ");
            }
            else if (roll < 75)
            {
                Gain(ItemKind::Gold, "Behind the books: ");
            }
            else
            {
                Say("Behind the books: dust, and a dead spider.");
            }
            break;
        }
        case Deed::Sleep: Sleep(); break;
        case Deed::SearchCamp:
        {
            const int roll = m_Random.Range(0, 99);
            if (roll < 40)
            {
                Carry(ItemKind::Snack, 1, "In the bedroll: ");
            }
            else if (roll < 65)
            {
                Carry(ItemKind::Potion, 1, "In the bedroll: ");
            }
            else if (roll < 85)
            {
                Gain(ItemKind::Gold, "In the bedroll: ");
            }
            else
            {
                Say("Ashes and a cracked cup. Nothing worth taking.");
            }
            break;
        }
        case Deed::PickLock: after = PickLock() ? After::All : After::Kept; break;
        case Deed::ForceLock:
        {
            // It opens, but the good things in it do not survive.
            const int found = m_Random.Range(8, 14) * m_Depth;
            m_Gold += found;
            m_SwingMs = kSwingMs;
            text.Compose("The lid splits. ", found, " gold, and broken glass.");
            Say(text.CStr());
            after = After::All;
            break;
        }
        case Deed::ReachIn:
            if (m_Random.Chance(15))
            {
                hurt(2);
                text.Compose("Something in there bites. HP ", m_Hp, ".");
                Say(text.CStr());
                after = After::Kept;
            }
            else
            {
                LootContainer("You fish it out: ", "Your hand finds the bottom. Nothing.");
                after = After::All;
            }
            break;
        case Deed::DrinkDeep: DrinkFountain(*feature); break;
        case Deed::Wash:
            heal(8);
            feature->used = true;
            text.Compose("Cold and clean. The sting goes out. HP ", m_Hp, ".");
            Say(text.CStr());
            break;
        case Deed::PryGem:
            if (!Carry(ItemKind::Gem, 1, "It comes free. "))
            {
                after = After::Kept;
                break;
            }
            // the eye is empty
            prop->state = 1;
            if (m_Random.Chance(45))
            {
                hurt(4);
                m_ShakeMs = kShakeMs;
                text.Compose("The gem comes free. So does his sword arm. HP ", m_Hp, ".");
                Say(text.CStr());
            }
            after = After::All;
            break;
        case Deed::Bow:
            m_MaxHp += 2;
            m_Hp += 2;
            text.Compose("You bow. Stone creaks. You stand taller. Max HP ", m_MaxHp, ".");
            Say(text.CStr());
            after = After::All;
            break;
        case Deed::ReadStone: Say(kEpitaphs[m_Random.Range(0, kEpitaphCount - 1)]); break;
        case Deed::Dig:
        {
            const Monster* risen = m_Depth > 1 && m_Random.Chance(35) ? wake() : nullptr;
            if (risen)
            {
                text.Compose("Your blade hits wood. The wood hits back: a ", StatsOf(risen->kind).name, "!");
                Say(text.CStr());
            }
            else if (m_Random.Chance(50))
            {
                Gain(PickLoot(true), "In the grave: ");
            }
            else
            {
                Gain(static_cast<ItemKind>(static_cast<int>(ItemKind::Moss) + GetZone()), "In the grave: ");
            }
            after = After::All;
            break;
        }
        case Deed::TakeFish:
            if (!Carry(ItemKind::Fish, 1, "Cold and slippery. "))
            {
                after = After::Kept;
                break;
            }
            prop->state = static_cast<uint8_t>(std::max(prop->state - 1, 0));
            after = prop->state > 0 ? After::Kept : After::Done;
            break;
        case Deed::DigBasket:
        {
            const int roll = m_Random.Range(0, 99);
            if (roll < 35)
            {
                Gain(ItemKind::Shell, "At the bottom: ");
            }
            else if (roll < 55)
            {
                Carry(ItemKind::Pearl, 1, "At the bottom: ");
            }
            else if (roll < 75)
            {
                Gain(ItemKind::Gold, "At the bottom: ");
            }
            else
            {
                Say("Scales and seaweed. Your hands stink.");
            }
            break;
        }
        case Deed::SearchCart:
        {
            const int roll = m_Random.Range(0, 99);
            if (roll < 60)
            {
                Gain(ItemKind::Ore, "Among the slag: ");
            }
            else if (roll < 80)
            {
                Carry(ItemKind::Gem, 1, "Among the slag: ");
            }
            else
            {
                Say("Slag. All of it slag.");
            }
            break;
        }
        case Deed::PushCart:
        {
            // It rolls off the way the hero faces, into whatever is there.
            constexpr int kRoll = 8;
            int hit = -1;
            for (int i = 1; i <= kRoll && hit < 0; ++i)
            {
                const Cell c = Ahead(at, m_Facing, i);
                if (!m_Map.IsWalkable(c) || PropAt(c) >= 0 || FeatureAt(c) >= 0)
                {
                    break;
                }
                hit = MonsterAt(c);
            }
            AddBreak(at, PropIndex(*prop));
            prop->present = false;
            m_ShakeMs = kShakeMs;
            m_Map.ComputeDistances(m_Hero);
            if (hit >= 0)
            {
                HurtMonster(hit, 10 + 2 * m_Depth, "The cart ploughs into the");
            }
            else
            {
                Say("It rattles off into the dark and hits something solid.");
            }
            ++m_Version;
            return;
        }
        case Deed::FeedCage:
        {
            int& food = Carried(ItemKind::Snack) > 0 ? m_Bag[static_cast<int>(ItemKind::Snack)]
                                                     : m_Bag[static_cast<int>(ItemKind::Fish)];
            if (food <= 0)
            {
                Say("You have nothing it would eat.");
                after = After::Kept;
                break;
            }
            --food;
            Say((prop->state & 1) != 0 ? "It takes the food. Then it tries for the fingers."
                                       : "It eats from your hand. Something like a purr.");
            // fed
            prop->state = static_cast<uint8_t>(prop->state | 2);
            break;
        }
        case Deed::OpenCage:
        {
            const bool fed = (prop->state & 2) != 0;
            if ((prop->state & 1) != 0)
            {
                Monster* out = wake();
                if (out)
                {
                    // Fed, it comes out slow.
                    out->frozen = fed ? 3 : 0;
                    text.Compose("A ", StatsOf(out->kind).name,
                                 fed ? " comes out slow, still chewing." : " comes out teeth first.");
                    Say(text.CStr());
                    after = After::All;
                    break;
                }
            }
            // A friend: it leaves something, more for having been fed.
            static constexpr std::array kThanks = { ItemKind::Heart, ItemKind::Elixir, ItemKind::Gem };
            const int last = static_cast<int>(kThanks.size()) - 1;
            Gain(fed ? kThanks[m_Random.Range(0, last)] : PickLoot(true), "It bolts, and leaves a gift: ");
            after = After::All;
            break;
        }
        case Deed::Prod:
            if (prop->state == 0)
            {
                Say("Wood. Only wood.");
                break;
            }
            // No chest: it runs, and drops what it kept.
            AddBreak(at, PropIndex(*prop));
            prop->present = false;
            m_Map.ComputeDistances(m_Hero);
            Gain(PickLoot(true), "It yelps and runs. It dropped: ");
            ++m_Version;
            return;
        case Deed::OpenChest:
            if (prop->state != 0)
            {
                hurt(4 + m_Depth / 3);
                AddBreak(at, PropIndex(*prop));
                prop->present = false;
                m_ShakeMs = kShakeMs;
                m_Map.ComputeDistances(m_Hero);
                text.Compose("The lid has teeth. HP ", m_Hp, ". It scuttles off.");
                Say(text.CStr());
                ++m_Version;
                return;
            }
            Gain(PickLoot(true), "Inside: ");
            after = After::All;
            break;
        case Deed::LookMirror:
        {
            const int roll = m_Random.Range(0, 99);
            if (roll < 30)
            {
                m_Map.RevealAll();
                Say("The glass shows the whole floor, as if from above.");
            }
            else if (roll < 55)
            {
                m_MaxMp += 2;
                m_Mp += 2;
                text.Compose("Your reflection nods to you. Max MP ", m_MaxMp, ".");
                Say(text.CStr());
            }
            else if (roll < 80)
            {
                hurt(3);
                text.Compose("Your reflection blinks first. Then it smiles. HP ", m_Hp, ".");
                Say(text.CStr());
            }
            else if (const Monster* out = wake())
            {
                text.Compose("It was not your reflection. A ", StatsOf(out->kind).name, " steps out.");
                Say(text.CStr());
            }
            else
            {
                Say("Only your own face, older than you remember.");
            }
            after = After::All;
            break;
        }
        case Deed::BreakMirror:
            AddBreak(at, PropIndex(*prop));
            prop->present = false;
            m_SwingMs = kSwingMs;
            m_Map.ComputeDistances(m_Hero);
            hurt(1);
            Gain(ItemKind::Gold, "Silver from behind the glass: ");
            ++m_Version;
            return;
        case Deed::Eat:
        {
            const ItemKind food = static_cast<ItemKind>(m_ThingItem);
            if (UseItem(food) != 0)
            {
                --m_Bag[m_ThingItem];
                TurnEnds();
            }
            return;
        }
        case Deed::Throw: ThrowFood(static_cast<ItemKind>(m_ThingItem)); return;
        case Deed::FillSkin:
            if (!Carry(ItemKind::Water, 1, "It gurgles full. "))
            {
                after = After::Kept;
                break;
            }
            feature->used = true;
            break;
        case Deed::PrayStone: Pray(*feature); break;
        case Deed::GiveName:
        {
            // The names the hero knows, one a time: each gives once a run.
            const int name = NextName();
            m_WordsUsed = static_cast<uint16_t>(m_WordsUsed | (name >= 0 && name < kKnownNames ? 1u << name : 0u));
            if (name == 0)
            {
                Carry(ItemKind::Snack, 1, "\"Puddle.\" The stone gives up a snack. ");
            }
            else if (name == 1)
            {
                m_Mp = m_MaxMp;
                Say("\"Halvard.\" It answers: he is below the below. MP full.");
            }
            else if (name == 2)
            {
                m_MaxMp += 2;
                m_Mp = m_MaxMp;
                text.Compose("\"Sigrun.\" Green light, for a moment. Max MP ", m_MaxMp, ".");
                Say(text.CStr());
            }
            else
            {
                // The three carved ducks' names: the dungeon dances, or stops.
                m_Legend.disco = !m_Legend.disco;
                ++m_LegendVersion;
                Say(m_Legend.disco ? "The ducks' names. The whole dungeon starts to dance." : "The dancing stops.");
            }
            break;
        }
        case Deed::SayHeartName:
            if (m_Shards >= Lore::kShards)
            {
                EnterSeam();
                return;
            }
            Say("The stone shivers: bring it his heart, whole.");
            break;
        case Deed::None: break;
    }
    if (prop && after == After::Done)
    {
        prop->done = static_cast<uint8_t>(prop->done | (1u << entry.price));
    }
    else if (prop && after == After::All)
    {
        prop->done = 0xFF;
    }
    ++m_Version;
}

}
