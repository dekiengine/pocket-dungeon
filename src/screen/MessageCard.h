#pragma once

// The message card at the bottom of the view: what just happened, for a few
// seconds. Someone speaking ("Puddle: Shiny!") gets their name on a tag and
// their words typed out a letter at a time. No engine: drawn into rows of
// RGB565 over the view.

#include <cstdint>
#include <string_view>

namespace Dungeon::MessageCard
{

// a letter of speech
constexpr int kTypeMs = 24;
// a message stays this long, speech once it is typed out
constexpr int kShownMs = 3500;

/// How long the speaker's name is when `text` is someone speaking, else 0:
/// the dungeon's voices, the bog trader, the village's people.
int SpeakerLength(std::string_view text);

/// How long `text` stays in all.
int ShownMs(std::string_view text);

/// How many letters are out `ageMs` after `text` was said: speech comes a
/// letter at a time, anything else all at once.
int Typed(std::string_view text, int ageMs);

/// Draws `text` with `typed` of its letters out, over view rows [firstRow,
/// firstRow + rowCount) of a view `width` by `height`, in columns [clipLeft,
/// clipRight). `dst` is the first of those rows, one every `stride` pixels.
/// `waits`: it stays until a key, and says so with a mark in its corner.
void Draw(uint16_t* dst, int stride, int firstRow, int rowCount, int clipLeft, int clipRight, int width, int height,
          std::string_view text, int typed, bool waits = false);

/// How many letters `text` has to type out (after the speaker's name).
int Letters(std::string_view text);

}
