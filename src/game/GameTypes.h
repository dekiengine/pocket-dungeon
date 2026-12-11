#pragma once

// The words the game is made of: what a key asks for, the kinds of monster,
// thing, weapon, spell and feature, the menus, the deeds a thing offers and
// the sounds the game asks for.

#include <cstdint>

namespace Dungeon
{

enum class Action : uint8_t
{
    None,
    Forward,
    Back,
    TurnLeft,
    TurnRight,
    StrafeLeft,
    StrafeRight,
    Wait,
    Restart,
    OpenBag,
    MenuUp,
    MenuDown,
    MenuSelect,
    MenuClose,
    OpenMagic,
    // use what is ahead: take it, open it, drink it, talk to it
    Interact,
    // the menu: the bag, the magic, the way home, the keys
    OpenMenu,
};

// In texture order. The cute ones live near the top, the fierce ones deep
// down; the last three are bosses.
enum class MonsterKind : uint8_t
{
    Droolblob,
    Candleghoul,
    Eyejar,
    Eyebat,
    Flamespider,
    Bonehound,
    Teasnail,
    Stewpot,
    Grimoire,
    Ragmummy,
    Slimewizard,
    Rockstack,
    // rare, runs away, worth a lot
    Glimmerjelly,
    // boss of floors 5, 20, 35...
    Mimic,
    // boss of floors 10, 25...
    Grubking,
    // boss of floors 15, 30...
    Hydragon,
    // the mimic in Halvard's hat, in the Seam
    Keeper,
    // what the last run left where it died
    Ghost,
};
constexpr int kMonsterKinds = 18;

enum class ItemKind : uint8_t
{
    Potion,
    Gold,
    Sword,
    Shield,
    Heart,
    Chest,
    Key,
    Scroll,
    Bomb,
    Wing,
    Elixir,
    // a page of Halvard's journal: the story, one page at a time
    Page,
    // Weapons: wield one (from the bag); the one in hand goes back in it.
    Blade,
    Axe,
    Spear,
    Dagger,
    Hammer,
    // a piece of Halvard's heart: four, one per zone
    Shard,
    // a rubber duck: three, kept over runs
    Duck,
    // Puddle's favourite; three earn his Pocket Staff
    Snack,
    // opens a locked chest, or breaks
    Lockpick,
    // worth a lot to Puddle
    Gem,
    // worth something to Puddle
    Goblet,
    // left by someone before you: read at once
    Note,
    // Materials for the village, one per zone (Village::kMaterials).
    Moss,
    Bone,
    Shell,
    Ore,
    // spring water from a fountain: drunk later
    Water,
    // a cave mushroom: a gamble to eat, a stew when cooked
    Glowcap,
    // raw; better cooked, or thrown to something hungry
    Fish,
    // out of a giant clam: worth a lot to Puddle
    Pearl,
    // unmarked: drinking it does anything
    Vial,
};
constexpr int kItemKinds = 33;

enum class Weapon : uint8_t
{
    // balanced, more critical hits
    Blade,
    // hits hard, sometimes misses
    Axe,
    // reaches two tiles
    Spear,
    // two quick stabs
    Dagger,
    // stuns now and then, smashes cracked walls
    Hammer,
};
constexpr int kWeapons = 5;

enum class Spell : uint8_t
{
    // a fireball down the corridor at the first monster in line
    FireBolt,
    Heal,
    // freezes everything near for a few turns
    Frost,
    // a jump forward of up to four tiles
    Blink,
    // the Pocket Staff's: folds the first foe ahead into the wall
    Fold,
};
constexpr int kSpells = 5;

// Halvard's journal, found a page at a time across runs.
constexpr int kLorePages = 12;

// Every five floors the dungeon changes: its walls, floor and ceiling, its
// props, and its boss on the fifth. Then round again.
constexpr int kZones = 4;
constexpr int kZoneFloors = 5;
// Things standing about in each zone's rooms: a barrel, a berry bush...
constexpr int kZoneProps = 4;
// ...and ones found in any zone: a bookshelf, a camp, a locked chest.
// A Prop's kind is one of its zone's below kZoneProps, a common one from it.
// bookshelf, camp, locked chest, pot, crates, cage, old chest, mirror
constexpr int kCommonProps = 8;
constexpr int kPropKinds = kZones * kZoneProps + kCommonProps;

// Things that stand on a tile and are not monsters: walking into one uses it.
enum class FeatureKind : uint8_t
{
    Fountain,
    Merchant,
    // pray once: a blessing, or not
    Shrine,
    // opens where a boss falls: home with everything
    PortalHome,
    // the village's villagers: talk to them
    Granny,
    Kid,
    // a building's keeper, inside it (CrawlerTextures::keepers)
    Keeper,
    // the man in the village's alley: sells what the dead dropped
    Fence,
    // the notice board in the square: the contracts
    Board,
};
constexpr int kFeatureKinds = 9;

enum class Menu : uint8_t
{
    None,
    Bag,
    Shop,
    // a diary page being read
    Page,
    Magic,
    // an echo stone (or an ending) being heard
    Echo,
    // the Keeper beaten: free Halvard, or take the staff
    Ending,
    // a book or a note being read
    Book,
    // the keys, shown once on the very first start
    Controls,
    // a thing standing about: what to do with it
    Thing,
    // someone speaking: a line, shut by a key
    Talk,
    // what a deed did, shown until a key (after a wait, for what was shut)
    Result,
    // the menu: bag, magic, the way home, the keys
    Main,
    // the keys, to change them (the Crawler's part)
    Keys,
    // standing on a way down: go, or not yet
    Descend,
    // the man in the alley: materials, for the village's gold
    Fence,
    // what the town has asked of the hero: taken, done, paid
    Contracts,
    // what was read: notes, books, the diary's pages, to read again
    Notes,
    // who made the game, from the menu
    Credits,
};

/// How what a deed did comes up (Menu::Result).
enum class Reveal : uint8_t
{
    // at once
    Now,
    // something shut was opened: a shape first, then what it is
    Opened,
    // something was struck: the blow and its pieces first, then the words
    Blow,
};

/// What can be done with a thing standing about: a line of its menu.
enum class Deed : uint8_t
{
    None,
    // a pack, a pile of bones
    Search,
    // a barrel's ale
    Drink,
    // a barrel, a pot, crates
    Smash,
    EatBerries,
    PickBerries,
    Pray,
    TakeOfferings,
    OpenCoffin,
    Knock,
    TouchCrystal,
    BreakCrystal,
    EatMushroom,
    PickMushrooms,
    ReachForPearl,
    Sharpen,
    MendArmour,
    Warm,
    Cook,
    // a weapon rack's two weapons
    TakeFirst,
    TakeSecond,
    Read,
    SearchShelf,
    Sleep,
    SearchCamp,
    PickLock,
    ForceLock,
    ReachIn,
    // a statue's eye
    PryGem,
    Bow,
    // a gravestone
    ReadStone,
    Dig,
    // a fish basket
    TakeFish,
    DigBasket,
    // a mine cart
    SearchCart,
    PushCart,
    OpenCage,
    FeedCage,
    // an old chest, which may not be one
    OpenChest,
    Prod,
    LookMirror,
    BreakMirror,
    // food from the bag
    Eat,
    // to something hungry, to keep it busy
    Throw,
    // a fountain
    FillSkin,
    DrinkDeep,
    Wash,
    // a stone listener: a blessing, or not
    PrayStone,
    // and a name it has not heard: it gives something back
    GiveName,
    // the name cut into Halvard's heart, once it is whole
    SayHeartName,
};
constexpr int kDeeds = static_cast<int>(Deed::SayHeartName) + 1;
// How many choices a thing offers at most (and then to leave it).
constexpr int kThingDeeds = 3;

/// Something that makes a sound and shows no other way: a drink, a lock, a
/// bell. The game says so; whatever plays sounds takes them.
enum class Cue : uint8_t
{
    Drink,
    Eat,
    Pray,
    Dig,
    Lock,
    Sharpen,
    Buy,
    Error,
    Heal,
    Teleport,
    Bell,
    Roar,
    Home,
    Bump,
    Spikes,
    // the weapon through the air
    Swing,
    // on something that does not give
    Clang,
    // on a wall that does
    Crack,
    // and the wall coming down
    Crumble,
    // a beer's feet
    Stumble,
};

}
