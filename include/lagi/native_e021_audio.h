#pragma once
#include "lagi/e021_audio_startup.h"
// Producer submits one event; only the native SCSP worker emits the group.
bool lagiQueueE021ExitRamp(int duration);
bool lagiQueueE021PrepareAudio();
lagi::E021AudioReadiness lagiE021AudioReadiness();
bool lagiQueueE021StartSound();
