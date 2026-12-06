#pragma once
#include <cstddef>
#include <cstdint>
namespace lagi {
enum class E021HeaderState {Waiting,Ready,Invalid};
// Native state2 still contains on-disc byte order. Do not invoke the shared
// in-place endian conversion until the complete admitted header is readable.
inline E021HeaderState checkE021StreamHeader(const std::uint8_t* bytes,std::size_t capacity,
                                            std::size_t available,std::size_t fileSize){
    if(!bytes||capacity<24||fileSize!=5850808)return E021HeaderState::Invalid;
    if(available<24)return E021HeaderState::Waiting;
    constexpr std::uint8_t expected[24]={0,0,0,24,1,16,0,0,0x56,0x22,0,0,0,0,0,60,0,0,0x1a,0xf4,0,0,0x0e,0x82};
    for(unsigned i=0;i<24;++i)if(bytes[i]!=expected[i])return E021HeaderState::Invalid;
    return E021HeaderState::Ready;
}
}
