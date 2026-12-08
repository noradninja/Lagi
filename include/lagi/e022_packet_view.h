#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <algorithm>
namespace lagi {
// A bounded view of a single admitted EPK packet in the native ring.
// Offsets are relative to the packet, not to physical Saturn memory.
struct E022PacketView {
    const std::uint8_t* ring{};
    std::size_t capacity{},cursor{},bytes{};
    bool valid()const{return ring&&capacity&&cursor<capacity&&bytes<=capacity;}
    bool span(std::size_t at,std::size_t n)const{return valid()&&at<=bytes&&n<=bytes-at;}
    bool copy(std::size_t at,void* out,std::size_t n)const{
        if(!span(at,n)||(n&&!out))return false;
        if(!n)return true;
        auto pos=at>=capacity-cursor?at-(capacity-cursor):cursor+at;
        auto first=std::min(n,capacity-pos);
        std::memcpy(out,ring+pos,first);
        if(n>first)std::memcpy(static_cast<std::uint8_t*>(out)+first,ring,n-first);
        return true;
    }
    std::uint32_t u32(std::size_t at)const{
        std::uint8_t b[4]{};copy(at,b,4);
        return (std::uint32_t(b[0])<<24)|(std::uint32_t(b[1])<<16)|(std::uint32_t(b[2])<<8)|b[3];
    }
};
struct E022FrameCommand {unsigned offset{},length{},opcode{};};
struct E022FramePlan {std::array<E022FrameCommand,6> commands{};unsigned count{};};
inline bool decodeE022Frame(const E022PacketView& p,E022FramePlan& out){
    if(!p.span(0,16)||p.bytes<872||p.bytes>916||p.u32(0)!=p.bytes||p.u32(4)!=0||p.u32(8)!=2||p.u32(12))return false;
    E022FramePlan plan;unsigned seen=0,subtitles=0;
    for(unsigned q=16;q<p.bytes;){
        if(!p.span(q,8)||plan.count>=plan.commands.size())return false;
        auto n=p.u32(q),op=p.u32(q+4);
        if(n<8||(n&3)||!p.span(q,n))return false;
        if(op==0){if(n!=20||(seen&1))return false;seen|=1;}
        else if(op>=16&&op<=19){constexpr unsigned lengths[]={392,212,212,20};auto bit=2u<<(op-16);if(n!=lengths[op-16]||(seen&bit))return false;seen|=bit;}
        else if(op==1){
            if(++subtitles>1||n<=8||n>52)return false;
            std::array<std::uint8_t,44> text{};if(!p.copy(q+8,text.data(),n-8))return false;
            bool ended=false;for(unsigned j=0;j<n-8;++j){auto c=text[j];if(!c)ended=true;else if(ended||c<32||c>126)return false;}
        }else if(op==2){if(++subtitles>1||n!=8)return false;}
        else return false;
        plan.commands[plan.count++]={q,n,op};q+=n;
    }
    if(seen!=31)return false;
    out=plan;return true;
}
// Bound the clock by the parser's real command frontier. At EOF the two
// authored header-only ticks may elapse, but never invent the endpoint.
inline bool e022ClockMayAdvance(unsigned frame,unsigned frontier,unsigned consumed,unsigned queued){
    if(frame>=3890||frontier>3888||consumed>3500208)return false;
    if(frame<frontier)return true;
    return consumed==3500208&&frontier==3888&&queued==0;
}
}
