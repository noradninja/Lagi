#pragma once
#include <cstdint>

// Producer-only opt-in diagnostic scope. Does not change effect data or lifetime.
namespace lagi::audit {
std::uint32_t set_particle_id(std::uint32_t id);
}
