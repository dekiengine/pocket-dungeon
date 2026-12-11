#pragma once

// The save file: what the game remembers over runs and the player's own
// settings, as JSON with a name for every value, so a value added later does
// not move the others and the file reads by eye:
//
//   {"deepest": 7, "pages": 3, "bank": 120, "materials": [2, 0, 0, 0], ...}
//
// Its own small writer and reader (numbers and lists of numbers are all it
// holds): no engine, no JSON library.

#include "world/Lore.h"

#include <cstdint>

namespace Dungeon::SaveFile
{

constexpr int kKeys = 9;

struct Data
{
    int deepest = 1;  // the deepest floor ever reached
    int pages = 0;    // diary pages read
    Legend legend;
    uint32_t keys[kKeys] = {};  // the keys that can be changed; all 0: the game's own
    int volume = -1;            // how loud, 0 to 100; -1: the game's own
};

/// The room a save needs, with some to spare.
constexpr int kMaxBytes = 640;

/// Writes `data` as JSON into `out` (`size` bytes). Returns its length, or 0
/// when it does not fit.
int Write(char* out, int size, const Data& data);

/// Reads what `text` holds into `data`: a value it does not name stays as it
/// is. False when `text` is not a save (not JSON at all).
bool Read(const char* text, Data& data);

}  // namespace Dungeon::SaveFile
