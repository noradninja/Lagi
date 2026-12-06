#pragma once
#include "lagi/e021_audio_startup.h"
#include "lagi/e021_audio_fence.h"
// All calls are game-thread only. A successful enqueue is not an ack.
// Generation comes from the scene receipt, not a current overlay pointer.
bool lagiQueueE021PrepareAudio(std::uint64_t generation);
lagi::E021AudioPhase lagiE021AudioPhase(std::uint64_t generation);
bool lagiE021AudioWorkerAvailable();
bool lagiQueueE021StartSound(std::uint64_t generation);
bool lagiQueueE021ExitRamp(std::uint64_t generation,int duration);
// Call after stopping the PCM owner and retiring scene audio producers.
// completed=true requires the authored ramp acknowledgement. The owner
// must retain its outcome separately and wait for Retired before advancing.
bool lagiQueueE021RetireAudio(std::uint64_t generation,bool completed);
