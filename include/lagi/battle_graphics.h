#pragma once
#include <cstddef>

// Platform-owned storage for the native 0602849A/06028668 graphics handoff.
// Resident video-file bytes are staged before native audio cleanup begins.
void* lagiCaptureBattleGraphics(bool includeFade);
bool lagiPrepareBattleGraphicsRestore(void* backup);
bool lagiRestoreBattleGraphics(void*& backup);
void lagiDiscardBattleGraphics(void*& backup);

// Called only at the checked growth commit boundary, after candidate validation.
// Keep the evolved canonical CGB across native field graphics restoration.
bool lagiPreserveBattleDragonTexture(const char* filename,std::size_t bytes);
