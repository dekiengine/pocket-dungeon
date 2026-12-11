#pragma once

// The contracts of Last Hearth: what its people ask of the hero, each a
// piece of what the town did in the Hunger Winter. Someone asks (a few lines,
// one at a time), the thing is done down below, and bringing word of it back
// pays: gold for the village, or something every run starts with from then
// on. Which are taken, done and paid is kept over runs (Legend::contracts,
// two bits each). No engine: who asks what, and the words.

#include "game/CrawlerGame.h"
#include "world/Lore.h"

#include <array>
#include <cstdint>

namespace Dungeon::Contracts
{

enum class Id : uint8_t
{
    // Gunnar: the bog trader owes for twelve meals
    Meals,
    // Ulf: his brother went down for water and walks the third floor
    Brother,
    // Hilde: a child's doll, in the Ossuary
    Doll,
    // Runa: the baron's ledger, on the carrion king
    Ledger,
    // Asgeir: what the echo stones say of Halvard
    Question,
    // Ingrid: three glowcaps carried home
    Herb,
    // Torvald: his father's hammer, by an anvil in the Foundry
    Hammer,
};
constexpr int kContracts = 7;

/// Who asks: the keepers by their building (Village::Building), then the
/// two who stand outside.
enum class Giver : uint8_t
{
    Torvald,
    Ingrid,
    Gunnar,
    Asgeir,
    Runa,
    Hilde = 6,
    Ulf = 7,
};

enum class State : uint8_t
{
    Unasked,
    Taken,
    // done below: word of it is owed to whoever asked
    Found,
    // paid
    Kept,
};

State GetState(const Legend& legend, Id id);
void SetState(Legend& legend, Id id, State state);
bool IsKept(const Legend& legend, Id id);

constexpr int kOfferLines = 3;
constexpr int kBackLines = 2;
constexpr int kHints = 3;

/// The words of one contract. Lines someone speaks start with their name
/// and fit a line of talk (63 characters).
struct Info
{
    const char* name;
    Giver giver;
    // on the notice board before it is taken: who wants a word
    const char* wants;
    // and where they are
    const char* where;
    std::array<const char*, kOfferLines> offer;
    const char* remind;
    std::array<const char*, kBackLines> back;
    // what the hero sees when it is done below (or null)
    const char* found;
    // and its picture
    ItemKind foundItem;
    // in the list: while taken, once found, once kept
    std::array<const char*, kHints> hints;
    // what keeping it gave
    const char* reward;
    // what Leif says of it afterwards
    const char* gossip;
};
const Info& GetInfo(Id id);

/// The contract `giver` is the one to ask for, or -1.
int Of(Giver giver);

/// How many echo stones the teacher's question needs heard.
constexpr int kEchoesAsked = 5;
/// The floor Orm walks.
constexpr int kOrmFloor = 3;
/// Glowcaps to carry home.
constexpr int kGlowcaps = 3;

}
