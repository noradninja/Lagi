#pragma once
#include <cstdint>
namespace lagi {
// Choose a visible source dot once per decoded frame. A single sample of
// the bounding box can otherwise land entirely in transparent padding.
struct ParticleSample {
    float u=0, v=0;
    bool valid=false;
};
inline ParticleSample particleSample(const std::uint32_t* pixels,unsigned w,unsigned h) {
    if (!pixels || !w || !h) return {};
    unsigned best=0,index=0;
    for (unsigned i=0;i<w*h;++i) {
        const unsigned c=pixels[i];
        if (!(c>>24)) continue;
        const unsigned score=1+(c&255)+((c>>8)&255)+((c>>16)&255);
        if (score>best) { best=score; index=i; }
    }
    if (!best) return {};
    return {(float(index%w)+0.5f)/w,(float(index/w)+0.5f)/h,true};
}
}
