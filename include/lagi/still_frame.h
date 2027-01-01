#pragma once
#include <cstdint>

namespace lagi::platform::renderer {
// A composited 4:3 still owns the whole frame, including fades and captions.
bool present_still(const std::uint32_t* pixels, unsigned width, unsigned height);
}
