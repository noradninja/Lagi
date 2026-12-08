#pragma once
#include "lagi/e021_audio_fence.h"
// Independent generation fence; game-thread producer only. The same native
// SCSP worker consumes E022 events. No success on queue admission alone.
bool lagiQueueE022PrepareAudio(std::uint32_t generation);
bool lagiQueueE022StartAudio(std::uint32_t generation);
bool lagiQueueE022RetireAudio(std::uint32_t generation,bool completed);
lagi::E021AudioPhase lagiE022AudioPhase(std::uint32_t generation);
