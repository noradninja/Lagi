#pragma once
#include <atomic>

namespace lagi::selector {
// One-based disc numbers. The launcher alone uses zero-based positions.
inline int requested = 0;
inline int returning = 0;
inline std::atomic<int> gain{30};

inline int highlight(int target, const bool (&available)[4]) {
    if (target>=1 && target<=4 && available[target-1]) return target-1;
    for (int i=0;i<4;++i) if (available[i]) return i;
    return -1;
}
}
