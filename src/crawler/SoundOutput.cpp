#include "crawler/SoundOutput.h"

#include <deki/LogSystem.h>

// The PicoCalc's speakers come from deki-clockworkpi-boards; on a computer,
// and in the editor's Play view, the sound card from deki-sdl3-integration.
#if defined(DEKI_PICO) && __has_include("PicoCalcSpeaker.h")
#include "PicoCalcSpeaker.h"
#define DUNGEON_HAS_SPEAKER 1
#elif !defined(DEKI_PICO) && __has_include("deki-sdl3-integration/SDL3SampleOutput.h")
#include "deki-sdl3-integration/SDL3SampleOutput.h"
#define DUNGEON_HAS_SOUND_CARD 1
#endif

namespace Dungeon
{

void SoundOutput::Start([[maybe_unused]] int rate, [[maybe_unused]] Fill fill, [[maybe_unused]] void* context)
{
#if defined(DUNGEON_HAS_SPEAKER)
    m_Started = true;
    if (!DekiClockworkPi::StartPicoCalcSpeaker(rate, fill, context))
    {
        DEKI_LOG_WARNING("Crawler: the speakers did not start; no sound");
    }
#elif defined(DUNGEON_HAS_SOUND_CARD)
    m_Started = DekiSdl3::SDL3SampleOutput::Start(rate, fill, context);
    if (!m_Started)
    {
        DEKI_LOG_WARNING("Crawler: no sound card to play through; no sound");
    }
#endif
}

SoundOutput::~SoundOutput()
{
#if defined(DUNGEON_HAS_SPEAKER)
    // Stopped whether or not they started, as the speakers always were.
    DekiClockworkPi::StopPicoCalcSpeaker();
#elif defined(DUNGEON_HAS_SOUND_CARD)
    if (m_Started)
    {
        DekiSdl3::SDL3SampleOutput::Stop();
    }
#endif
}

}
