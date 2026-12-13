#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>
namespace lagi {
// Addresses are meaningful only within their originating field overlay.
// Reject unterminated strings rather than passing arbitrary bytes to VDP2.
struct NavigatorOverlayView {
    const std::uint8_t* data=nullptr;
    std::size_t size=0;
    std::uint32_t base=0;
    const std::uint8_t* bytes(std::uint32_t address,std::size_t count) const {
        if(!data || address<base)return nullptr;
        const std::size_t offset=address-base;
        return offset<=size && count<=size-offset ? data+offset : nullptr;
    }
    const char* text(std::uint32_t address) const {
        if(!address)return nullptr;
        const auto* start=bytes(address,1);
        if(!start || !std::memchr(start,0,size-std::size_t(address-base)))return nullptr;
        return reinterpret_cast<const char*>(start);
    }
    std::uint32_t word(std::uint32_t address) const {
        const auto* p=bytes(address,4);
        if(!p)return 0;
        return (std::uint32_t(p[0])<<24)|(std::uint32_t(p[1])<<16)|
            (std::uint32_t(p[2])<<8)|p[3];
    }
    std::uint32_t defaultText(std::uint32_t table) const {
        if(!table)return 0;
        const auto script=word(table);
        if(!script || script>0xfffffffcu)return 0;
        const auto address=word((script+3u)&~3u);
        return text(address)?address:0;
    }
};
constexpr std::uint32_t navigatorDefaultTable(std::string_view name) {
    if(name=="FLD_A3.PRG")return 0x06095A28u;
    if(name=="FLD_A5.PRG")return 0x060A1470u;
    return 0; // No unverified native default address for future overlays.
}
}
