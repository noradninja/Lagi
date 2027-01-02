#pragma once
#include <cstdint>
#include <vector>

namespace lagi::change {
using Bytes = std::vector<std::uint8_t>;
using Frame = std::vector<std::uint32_t>;
constexpr unsigned width = 704, height = 448;

inline unsigned word(const Bytes& data, unsigned offset) {
    return unsigned(data[offset]) * 256 + data[offset+1];
}

inline unsigned cell(unsigned x, unsigned y) {
    return (x & 8)*8 + (y & 8)*16 + (y & 7)*8 + (x & 7);
}

// CHANGE.PRG uses two 32x32 pages of 16x16 cells for the background.
// The 4-bit message plane has half the density and starts at scroll Y=16.
inline bool decode(const Bytes& program, const Bytes& bgMap, const Bytes& bg,
                   const Bytes& map, const Bytes& text, unsigned page, Frame& frame,
                   bool replaceInstructions=false) {
    if (program.size()<0x950 || bgMap.size()<4096 || page>=map.size()/2048)
        return false;
    frame.resize(width*height);
    for (unsigned y=0; y<height; ++y) {
        for (unsigned x=0; x<width; ++x) {
            unsigned tx=x/2, ty=y/2+16;
            unsigned tile=word(map, page*2048+2*(ty/16*32+tx/16));
            if (tile<0x300) return false;
            unsigned offset=(tile-0x300)*128+cell(tx,ty)/2;
            if (offset>=text.size()) return false;
            unsigned ink=(text[offset] >> ((tx&1)?0:4)) & 15;
            // Keep the original disc heading. Rows 12 and 13 contain the
            // Saturn CD Door instructions on all four swap pages.
            if (replaceInstructions && page<4 && ty/16>=12) ink=0;
            unsigned color;
            if (ink) {
                color=word(program,0x530+2*ink);
            } else {
                tile=word(bgMap,(x/512)*2048+2*(y/16*32+(x/16)%32));
                if (tile<0x400) return false;
                offset=(tile-0x400)*128+cell(x,y);
                if (offset>=bg.size()) return false;
                color=word(program,0x750+2*bg[offset]);
            }
            auto channel=[ink](unsigned v) {
                int c=int(v&31)*255/31-(ink?0:64);
                return unsigned(c<0?0:c);
            };
            frame[y*width+x]=0xff000000u|channel(color)|(channel(color>>5)<<8)|
                (channel(color>>10)<<16);
        }
    }
    return true;
}
}
