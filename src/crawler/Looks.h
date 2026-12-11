#pragma once

// What the Crawler draws the world with, all of it in flash: each zone's walls,
// floors and ceiling, the village's houses, the insides of buildings, the hand
// in view, the textures that glow, and the textures handed to the game for its
// billboards.

#include "game/CrawlerTextures.h"
#include "game/GameTypes.h"
#include "render/Raycaster.h"
#include "world/Village.h"

#include <array>
#include <cstdint>
#include <span>

namespace Dungeon::Looks
{

/// A place's look: its walls (the first the commonest), its cracked wall,
/// floors (the first the commonest), ceiling and echo stone.
struct PlaceLook
{
    std::array<const Texture*, Raycaster::kMaxWallKinds> walls{};
    int wallCount = 1;
    const Texture* cracked = nullptr;
    std::array<const Texture*, Raycaster::kMaxFloorKinds> floors{};
    const Texture* ceiling = nullptr;
    const Texture* echo = nullptr;
};

/// A zone of the dungeon (the Seam looks like the forge).
const PlaceLook& ZoneLook(int zone);
/// The village: house walls, cobbles, no ceiling (the sky).
const PlaceLook& VillageLook();
/// Inside a building: plank walls, floorboards, a beamed ceiling.
const PlaceLook& InteriorLook();

/// True for an echo stone of a zone other than `zone`: those do not glow there.
bool IsOtherZonesEcho(const Texture* texture, int zone);

/// A zone's cracked wall after `blows` blows (at least one).
const Texture* BrokenWall(int zone, int blows);

/// Each building's front by Village::Building, then the ruin they all start as.
inline constexpr int kVillageFronts = Village::kBuildings + 1;
std::span<const Texture* const, kVillageFronts> VillageFronts();
/// The houses' upper storeys and roofs: two kinds for any house...
std::span<const Texture* const, 2> VillageTops();
/// ...and, beside VillageFronts, the tower's and the ruin's own (null: any
/// house's).
std::span<const Texture* const, kVillageFronts> VillageFrontTops();

/// The village's sky, and the cloth roof over its alley.
const Texture& Sky();
const Texture& Canopy();
/// A vault's door, the same in every zone.
const Texture& Door();
/// A floor's marks, the same in every zone: the stairs' hole, spikes, the
/// door's rune.
const Texture& StairsHole();
const Texture& Spikes();
const Texture& Rune();
/// The mote the view's effects draw sparks and dust with.
const Texture& Dust();

/// The hand in view, holding `weapon`.
const Texture* Hand(Weapon weapon);
/// The colour a spell (a Spell) flashes the view.
uint16_t SpellFlash(int spell);

/// The textures whose glowing colours pulse: lava, water, crystals, flames.
std::span<const Texture* const> GlowingTextures();

/// The textures the game hands out with its billboards, as they are in flash.
const CrawlerTextures& BillboardTextures();

}
