#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace lagi {
// Experimental artwork affects only normal LUT sprites from explicitly
// tagged HUD producers. Size describes packed high-nibble-first 4bpp.
struct BattleHudExtension {
    std::uint16_t originalSize, size, relativeSource;
    std::int16_t dx, dy;
    const std::uint8_t* pixels;
    std::size_t bytes;
    constexpr unsigned originalWidth() const { return ((originalSize>>8)&63u)*8u; }
    constexpr unsigned originalHeight() const { return originalSize&255u; }
    constexpr unsigned width() const { return ((size>>8)&63u)*8u; }
    constexpr unsigned height() const { return size&255u; }
    constexpr unsigned originalBytes() const { return originalWidth()*originalHeight()/2u; }
    template<class Command> bool accepts(const Command& c) const {
        return c.cmdCtrl==0x1000 && c.cmdPmod==0x88 && c.cmdSize==originalSize &&
            int(c.cmdColr)-int(c.cmdSrca)==0x2ED0-int(relativeSource);
    }
    bool matchesOriginal(const std::uint8_t* original) const {
        if(!original || dx>0 || dy>0 || (-dx)%2 ||
           unsigned(-dx)+originalWidth()>width() ||
           unsigned(-dy)+originalHeight()>height() ||
           bytes!=width()*height()/2u)return false;
        for(unsigned y=0;y<originalHeight();++y)
            if(std::memcmp(original+y*originalWidth()/2u,
                pixels+(y+unsigned(-dy))*width()/2u+unsigned(-dx)/2u,
                originalWidth()/2u))return false;
        return true;
    }
    template<class Command> void place(Command& c) const {
        c.xa=static_cast<std::int16_t>(int(c.xa)+dx);
        c.ya=static_cast<std::int16_t>(int(c.ya)+dy);
        c.cmdSize=size;
    }
};
} // namespace lagi
