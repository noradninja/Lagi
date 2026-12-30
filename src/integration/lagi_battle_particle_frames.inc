#include "lagi/stable_overlay_resource_cache.h"
// The BTL_A3_2 data object is a process-lifetime singleton. Native particle
// tasks borrow immutable animation tables from that overlay. Keep the same
// stable ownership in the C++ adapter instead of replacing one shared vector.
static const std::vector<sVdp1Quad>& lagiBattleParticleFrames(sSaturnPtr source)
{
    static lagi::StableOverlayResourceCache<sSaturnMemoryFile, std::vector<sVdp1Quad>> tables;
    return tables.get(source.m_file, static_cast<u32>(source.m_offset),
                      [&] { return initVdp1Quad(source); });
}
