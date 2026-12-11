#pragma once

// The textures the game hands out with its billboards, by kind.

#include "game/GameTypes.h"
#include "render/Raycaster.h"
#include "world/Village.h"

#include <array>

namespace Dungeon
{

/// The textures CrawlerGame hands out with its billboards.
struct CrawlerTextures
{
    std::array<const Texture*, kMonsterKinds> monsters{};
    std::array<const Texture*, kItemKinds> items{};
    std::array<const Texture*, kFeatureKinds> features{};
    // the zones' (zone by zone), then the common ones
    std::array<const Texture*, kPropKinds> props{};
    // two flame frames
    std::array<const Texture*, 2> torch{};
    // a fire bolt in flight
    const Texture* bolt = nullptr;
    // their icons, for the magic menu
    std::array<const Texture*, kSpells> spells{};
    // Things drawn from eight sides, in the order Raycaster::ViewIndex gives
    // (front, front right, right, back right, back, back left, left, front
    // left); empty for things that look the same from everywhere.
    std::array<std::array<const Texture*, 8>, kPropKinds> propViews{};
    std::array<const Texture*, 8> torchViews{};
    // inside each building, by Village::Building
    std::array<const Texture*, Village::kBuildings> keepers{};
    // A clay pot's other shapes: which one stands where goes by its tile, so
    // pots huddled together are not all alike.
    std::array<const Texture*, 2> pots{};
    // What a thing looks like once nothing is left to do with it (an open
    // chest, a bush picked bare), where it has such a picture; and a
    // fountain drunk dry.
    std::array<const Texture*, kPropKinds> spent{};
    const Texture* fountainDry = nullptr;
    // The wall of the place, for the colour of what a blow knocks off it.
    const Texture* rubble = nullptr;
};

}
