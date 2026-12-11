#pragma once

// The game's sounds, made as they play: three voices of square, triangle and
// noise, as an old console's sound chip would. No samples, no files: each
// sound is a few notes in a table, and Render fills a buffer with what the
// voices are playing. No engine: whatever plays audio asks Render for more.
//
// Play may be called from the game while Render runs from an audio callback
// or an interrupt: the sounds asked for wait in a small ring that one side
// only writes and the other only reads.

#include <array>
#include <atomic>
#include <cstdint>

namespace Dungeon::Chip
{

enum class Sfx : uint8_t
{
    Step,
    // a wall, or nothing to do
    Bump,
    Hit,
    Critical,
    Miss,
    Hurt,
    Kill,
    Pickup,
    Coin,
    // something shut, coming open
    Unwrap,
    // what was in it
    Reveal,
    Smash,
    LevelUp,
    Door,
    Stairs,
    Fall,
    Echo,
    // a letter of someone speaking
    Talk,
    MenuMove,
    MenuSelect,
    MenuClose,
    Spell,
    Trap,
    Drink,
    Eat,
    // a prayer, a blessing
    Chime,
    Dig,
    Lock,
    // a blade on a stone
    Scrape,
    Buy,
    Error,
    Heal,
    // the floor folding
    Warp,
    Bell,
    Roar,
    Home,
    NewFloor,
    Heartbeat,
    Drip,
    Wind,
    Crackle,
    Birds,
    // a weapon through the air
    Swing,
    // on stone that does not give
    Clang,
    // on a wall that does
    Crack,
    // and the wall coming down
    Crumble,
    Stumble,
};
constexpr int kSounds = static_cast<int>(Sfx::Stumble) + 1;

/// A tune that plays under the sounds, round and round, on voices of its own.
enum class Music : uint8_t
{
    None,
    Title,
};

struct Note;

class Player
{
public:
    static constexpr int kVoices = 3;

    /// Asks for a sound: it starts with the next Render. One too many at
    /// once is dropped.
    void Play(Sfx sfx);

    /// The tune to play from now on (from its start), or None for none.
    /// Asking again for the one playing changes nothing.
    void SetMusic(Music music) { m_TuneAsked.store(static_cast<uint8_t>(music), std::memory_order_relaxed); }

    /// 0 (silent) to 100. Boards with a speaker start low.
    void SetVolume(int percent);
    int GetVolume() const { return m_Volume.load(std::memory_order_relaxed); }

    /// Fills `out` with `frames` samples of what is playing, signed 16-bit
    /// mono at `sampleRate` a second; silence when nothing is.
    void Render(int16_t* out, int frames, int sampleRate);

    /// True while any voice sounds or a sound waits to start.
    bool IsPlaying() const;

private:
    struct Voice
    {
        // the note sounding, null: silent
        const Note* note = nullptr;
        // notes of its sound after this one
        uint8_t left = 0;
        uint32_t phase = 0;
        // phase a sample, for the pitch now
        uint32_t step = 0;
        // of this note
        int32_t samplesLeft = 0;
        // this note's length
        int32_t samples = 1;
        // the noise's shift register
        uint16_t noise = 0x4A3D;
        // the noise's level until it steps again
        int16_t last = 0;
        // when it started: the oldest is taken first
        uint8_t order = 0;
        // A tune's part: its first note and how many, to go round again.
        const Note* first = nullptr;
        uint8_t count = 0;
    };
    static constexpr int kTuneVoices = 2;

    static constexpr int kPending = 8;
    // written by Play
    std::atomic<uint8_t> m_Asked{ 0 };
    // written by Render
    std::atomic<uint8_t> m_Taken{ 0 };
    std::array<uint8_t, kPending> m_Pending{};
    std::atomic<int> m_Volume{ 50 };
    std::array<Voice, kVoices> m_Voices;
    uint8_t m_Order = 0;
    std::atomic<uint8_t> m_TuneAsked{ 0 };
    // Render's
    uint8_t m_TunePlaying = 0;
    std::array<Voice, kTuneVoices> m_TuneVoices;

    void StartTune(Music music, int sampleRate, uint32_t turnPerHz);
    static void RenderVoice(Voice& voice, int16_t* out, int frames, int sampleRate, int volume, uint32_t turnPerHz);

    void Start(Sfx sfx, int sampleRate, uint32_t turnPerHz);
    static void Tune(Voice& voice, int hz, uint32_t turnPerHz);
};

}
