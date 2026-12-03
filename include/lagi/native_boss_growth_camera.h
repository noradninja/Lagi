#pragma once
#include <cstdint>
#include <vector>
struct s_workArea;
// 0605F6EC: create an owned MDLCHG camera child beneath the growth task.
// Caller must retire any previous camera, and own the phase346 restore.
s_workArea* lagiStartBossGrowthCamera(s_workArea* parent,const std::vector<std::uint8_t>& bytes);
// Stop only this camera; no completion or battle-end signal. Engine-owned
// camera vectors survive deletion; the growth controller restores preset.
bool lagiStopBossGrowthCamera(s_workArea*& camera);
