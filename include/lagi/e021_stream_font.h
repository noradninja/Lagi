#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace lagi {
constexpr std::size_t e021FontPacketBytes=676,e021FontPayloadBytes=660;
using E021FontWords=std::array<std::uint16_t,e021FontPayloadBytes/2>;
// MAIN0600F2B0 copies packet+16, length-16. Decode native words rather
// than passing big-endian Saturn data to the host u16 font renderer.
inline bool decodeE021FontPacket(const std::uint8_t* ring,std::size_t ringSize,std::size_t offset,E021FontWords& out){
    if(!ring||ringSize<e021FontPacketBytes||offset>=ringSize)return false;
    auto byte=[&](std::size_t i){const auto left=ringSize-offset;return ring[i<left?offset+i:i-left];};
    auto word=[&](std::size_t i){return unsigned(byte(i))*256+byte(i+1);};
    auto lng=[&](std::size_t i){return (std::uint32_t(word(i))<<16)|word(i+2);};
    if(lng(0)!=e021FontPacketBytes||lng(4)!=2||lng(8)||lng(12)||word(16)!=20||word(18)!=4)return false;
    // Header is16 bytes;20 glyphs x32 bytes; four alignment bytes.
    for(unsigned i=20;i<32;++i)if(byte(i))return false;
    for(unsigned i=672;i<676;++i)if(byte(i))return false;
    E021FontWords decoded{};
    for(std::size_t i=0;i<decoded.size();++i)decoded[i]=static_cast<std::uint16_t>(word(16+i*2));
    out=decoded;return true;
}
}
