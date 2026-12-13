#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace lagi {
// Exact dependency cache for the two-plane 4bpp menu backing only. The
// renderer records each map word and character row it actually reads.
// A block may conservatively include unrelated bytes; never omit a read.
class MenuBackingCache {
public:
    static constexpr std::size_t vramBytes=0x80000;
    static constexpr std::size_t blockBytes=1024;
    static constexpr std::size_t blockCount=vramBytes/blockBytes;
    static constexpr std::size_t paletteBytes=512; // CRAM 0xC00..0xDFF
    using Key=std::array<int,4>;

    void invalidate() { valid_=false; }
    bool matches(const Key& key,const std::uint8_t* vram,const std::uint8_t* palette) const {
        if(!valid_ || key!=key_ || std::memcmp(palette_.data(),palette,paletteBytes))return false;
        for(std::size_t i=0;i<count_;++i) {
            const auto offset=std::size_t(blocks_[i])*blockBytes;
            if(std::memcmp(vram_.data()+offset,vram+offset,blockBytes))return false;
        }
        return true;
    }
    void begin() { valid_=false; count_=0; seen_.fill(false); }
    void read(std::size_t offset,std::size_t size) {
        if(!size || offset>=vramBytes)return;
        const auto available=vramBytes-offset;
        if(size>available)size=available;
        const auto end=(offset+size-1)/blockBytes;
        for(auto block=offset/blockBytes;block<=end;++block) {
            if(!seen_[block]) { seen_[block]=true; blocks_[count_++]=static_cast<std::uint16_t>(block); }
        }
    }
    void seal(const Key& key,const std::uint8_t* vram,const std::uint8_t* palette) {
        key_=key;
        for(std::size_t i=0;i<count_;++i) {
            const auto offset=std::size_t(blocks_[i])*blockBytes;
            std::memcpy(vram_.data()+offset,vram+offset,blockBytes);
        }
        std::memcpy(palette_.data(),palette,paletteBytes);
        valid_=true;
    }
    std::size_t blocks() const {return count_;}
private:
    std::array<std::uint8_t,vramBytes> vram_{};
    std::array<std::uint8_t,paletteBytes> palette_{};
    std::array<bool,blockCount> seen_{};
    std::array<std::uint16_t,blockCount> blocks_{};
    Key key_{};
    std::size_t count_=0;
    bool valid_=false;
};
} // namespace lagi
