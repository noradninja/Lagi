#pragma once
struct s_workArea;
// Only Gigralyph (remapped overlay 11/sub0) is supported here.
// False leaves the result task in charge; never fall back to ordinary exit.
bool lagiDispatchGarilBossGrowth(s_workArea* result);
