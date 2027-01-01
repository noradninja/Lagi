#pragma once
#include "lagi/change_art.h"

namespace lagi::change {
// Published and consumed exclusively by the Azel thread. The renderer copies
// pixels under its slot guard before the next task tick.
inline const Frame* current = nullptr;
}
