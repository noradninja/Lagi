#pragma once
#include "lagi/e022_packet_view.h"
#include <cstring>
namespace lagi {
enum class E022HeaderState {waiting,ready,invalid};
inline E022HeaderState checkE022Header(const std::uint8_t* data,std::size_t capacity,std::size_t available,std::size_t fileSize){
    if(!data||capacity<24||fileSize!=3500208)return E022HeaderState::invalid;
    if(available<24)return E022HeaderState::waiting;
    constexpr std::uint8_t expected[]={0,0,0,24,1,16,0,0,0x56,0x22,0,0,0,0,0,60,0,0,0x0f,0x32,0,0,0x08,0xd1};
    return std::memcmp(data,expected,sizeof(expected))?E022HeaderState::invalid:E022HeaderState::ready;
}
inline bool validateE022Outer(const E022PacketView& p,unsigned consumed){
    if(!p.span(0,16)||p.bytes!=p.u32(0)||p.u32(0)%4||consumed>3500208||p.bytes>3500208-consumed)return false;
    const auto op=p.u32(4),arg=p.u32(8),keys=p.u32(12);
    if(consumed==24)return op==2&&p.bytes==740&&!arg&&!keys;
    if(consumed==764)return op==17&&p.bytes==31796&&arg==14004&&keys==0x0004004c;
    if(consumed==32560)return op==18&&p.bytes==34564&&arg==15652&&keys==0x0004004c;
    if(consumed==67124)return op==19&&p.bytes==18524&&arg==732&&keys==0x0004000c;
    if(consumed<85648)return false;
    if(op==0)return p.bytes>=872&&p.bytes<=916&&arg==2&&!keys;
    // All four FFFFFFFF markers are ordinary PCM-bearing packets. Never
    // stop the stream or discard their samples solely because of that marker.
    return op==1&&p.bytes>=1280&&p.bytes<=11040&&(arg==0||arg==0xffffffffu)&&!keys;
}
}
