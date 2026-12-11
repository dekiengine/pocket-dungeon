#pragma once

// Where the chip's samples go: the PicoCalc's speakers (pulled from an
// interrupt), or a computer's sound card (pulled from SDL's audio thread, the
// editor's Play view included). Started once; stopped when it goes.

#include <cstdint>

namespace Dungeon
{

class SoundOutput
{
public:
    /// Fills `out` with `frames` samples; `context` is what Start was given.
    using Fill = void (*)(void* context, int16_t* out, int frames);

    SoundOutput() = default;
    SoundOutput(const SoundOutput&) = delete;
    SoundOutput& operator=(const SoundOutput&) = delete;
    ~SoundOutput();

    /// Starts pulling `rate` samples a second from `fill`. Says so in the log
    /// when there is nothing to play through.
    void Start(int rate, Fill fill, void* context);

private:
    bool m_Started = false;
};

}
