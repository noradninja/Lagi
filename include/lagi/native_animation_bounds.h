#pragma once
#include <cstddef>
#include <cstdint>

namespace lagi {
// Preflight the exact bytes consumed by Azel's sAnimationData parser.
// No decoding, allocations, caching, or change to valid animation playback.
inline bool nativeAnimationBounds(const std::uint8_t* data,std::size_t size,
                                  std::uint32_t entry) {
    const auto contains=[&](std::size_t at,std::size_t bytes){
        return at<=size && bytes<=size-at;
    };
    const auto u16=[&](std::size_t at){return unsigned(data[at])*256u+data[at+1];};
    const auto u32=[&](std::size_t at){return std::uint32_t(u16(at))<<16|u16(at+2);};
    if(!data||!contains(entry,4))return false;
    const std::size_t offset=u32(entry);
    if(!offset||!contains(offset,2))return false;
    // Upstream explicitly accepts the zero-flags sentinel.
    if(!u16(offset))return true;
    if(!contains(offset,12))return false;
    const std::size_t remaining=size-offset;
    const unsigned bones=u16(offset+2);
    const std::size_t headers=u32(offset+8);
    if(headers>remaining||std::size_t(bones)*56u>remaining-headers)return false;
    for(unsigned bone=0;bone<bones;++bone) {
        const std::size_t h=offset+headers+std::size_t(bone)*56u;
        for(unsigned channel=0;channel<9;++channel) {
            const unsigned count=u16(h+channel*2u);
            // The native reader uses signed lengths; nonpositive means no reads.
            if(!count||(count&0x8000u))continue;
            const std::size_t track=u32(h+20u+channel*4u);
            if(track>remaining||std::size_t(count)*2u>remaining-track)return false;
        }
    }
    return true;
}
} // namespace lagi
