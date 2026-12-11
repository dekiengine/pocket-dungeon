#pragma once

// What stands, lies and happens in a place: monsters, things on the floor,
// torches, props and features, the events the screen shows, the prompt for
// what the hero faces and a line of a menu.

#include "game/GameTypes.h"
#include "render/Raycaster.h"
#include "world/DungeonMap.h"

#include <cstdint>

namespace Dungeon
{

struct Monster
{
    MonsterKind kind = MonsterKind::Droolblob;
    Cell at;
    // where it glides from this turn
    Cell from;
    int hp = 1;
    // > 0 while it shows being hit
    int hurtMs = 0;
    // > 0 while it lunges at the hero
    int lungeMs = 0;
    // where its idle bob starts, so they do not bob together
    int phase = 0;
    // turns it cannot act (frost, a hammer's stun)
    int frozen = 0;
    int maxHp = 1;
    bool alive = false;
    // someone a contract is about: Orm
    bool named = false;
};

struct Item
{
    ItemKind kind = ItemKind::Potion;
    Cell at;
    bool taken = true;
};

/// A torch on a wall: it stands out from the wall a little, and lights it.
struct Torch
{
    // where the flame is, tile units
    Fix x = 0;
    Fix y = 0;
    // the way it faces, out from its wall
    uint8_t facing = 0;
    bool present = false;
};

/// Something standing in a room that blocks the way: zone dressing.
struct Prop
{
    Cell at;
    // which of its zone's kZoneProps, or with `fixed` a kPropInfo index
    uint8_t kind = 0;
    // the same prop in any zone: a building's furnishing
    bool fixed = false;
    // `kind` is a place in the props' table: a themed room's thing, from any zone
    bool any = false;
    bool present = false;
    // which of its choices are used up, a bit each
    uint8_t done = 0;
    // a barrel's gulps left, who is in a coffin or a cage, a rack's two weapons
    uint8_t state = 0;
    // the way its front faces, away from the wall behind it
    uint8_t facing = 1;
};

struct Feature
{
    FeatureKind kind = FeatureKind::Fountain;
    Cell at;
    bool present = false;
    // a fountain drunk dry
    bool used = false;
};

/// Something that just happened in the world, for the screen to show: a
/// number over a monster, sparks, a kill's splash.
enum class EventKind : uint8_t
{
    Hit,
    Critical,
    Miss,
    Kill,
    // a pot or a crate smashed: its pieces fly
    Break,
    // a blow on a wall: stone flies from the wall ahead
    Chip,
};
struct Event
{
    EventKind kind = EventKind::Hit;
    // the damage, for a hit
    int amount = 0;
    Cell at;
    MonsterKind monster = MonsterKind::Droolblob;
    // for a Break: the prop's place in the tables (CrawlerTextures::props)
    int prop = -1;
};

/// What the hero faces, for the prompt over the view: its name, what using
/// it does (Action::Interact), a line about it, and for a monster its health.
struct Target
{
    // nullptr: nothing there worth a prompt
    const char* name = nullptr;
    // nullptr: nothing to do with it (any more)
    const char* verb = nullptr;
    const char* detail = nullptr;
    // a monster's, -1 for anything else
    int hp = -1;
    int maxHp = 0;
    // What it costs, for a building to raise: the gold and the material
    // (a Village material) it needs and the village has. -1: no cost.
    int needGold = -1;
    int haveGold = 0;
    int material = 0;
    int needMaterial = 0;
    int haveMaterial = 0;
    // what paying it gives
    const char* gain = nullptr;
};

/// One line of the open menu: a thing in the bag (count) or for sale
/// (price, stock).
struct MenuEntry
{
    ItemKind item = ItemKind::Potion;
    int count = 0;
    int price = 0;
    // in the Magic menu: which Spell, its MP cost in price
    int spell = -1;
    // a line that is not a thing: "Feed Puddle"
    const char* label = nullptr;
    // In a thing's menu: what the line does, which of its choices it is
    // (price) and whether it can be done now (count).
    Deed deed = Deed::None;
};

}
