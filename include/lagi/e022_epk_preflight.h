#pragma once
#include "lagi/e021_epk_preflight.h"
namespace lagi {
constexpr unsigned e022DragonPoseRecords=32;
constexpr unsigned e022FontPacketBytes=740;
using E022FontWords=std::array<std::uint16_t,(e022FontPacketBytes-16)/2>;
inline bool decodeE022FontPacket(const E021Bytes& b,E022FontWords& out){
    if(b.base||b.size!=e022FontPacketBytes||!b.span(0,b.size)||
       b.longword(0)!=b.size||b.longword(4)!=2||b.longword(8)||b.longword(12)||
       b.word(16)!=22||b.word(18)!=4)return false;
    for(unsigned i=20;i<32;++i)if(b.byte(i))return false;
    for(unsigned i=736;i<740;++i)if(b.byte(i))return false;
    E022FontWords decoded{};
    for(unsigned i=0;i<decoded.size();++i)decoded[i]=static_cast<std::uint16_t>(b.word(16+2*i));
    out=decoded;return true;
}
struct E022ActorShape { unsigned total,split,pose,bones; };
inline constexpr std::array<E022ActorShape,3> e022ActorShapes{{
    {31796,14004,0x4c,17},{34564,15652,0x4c,17},{18524,732,0x0c,1}
}};
inline bool e022ActorPacket(unsigned slot,unsigned total,unsigned split,unsigned hierarchy,unsigned pose){
    if(slot<1||slot>3)return false; // slot zero is borrowed, never allocated by EPK
    const auto& s=e022ActorShapes[slot-1];
    return total==s.total&&split==s.split&&hierarchy==4&&pose==s.pose;
}
struct E022EpkSummary {
    unsigned packets{},framePackets{},frames{},audioPackets{},audioEnds{},modelPackets{},fontPackets{},commands{},poseUpdates{},subtitles{},clears{},maxPacket{};
    std::uint64_t pcmFrames{};
};
// Exact-read, bounded, read-only admission for the traced Disc 1 revision.
// The borrowed dragon's real pose storage must be checked separately at binding.
template<class Read>bool preflightE022Epk(std::uint64_t size,Read read,E022EpkSummary& out){
    if(size!=3500208)return false;
    std::array<std::uint8_t,24> header{};
    if(!read(0,header.data(),header.size()))return false;
    E021Bytes h{header.data(),header.size(),0};
    if(h.longword(0)!=24||h.longword(4)!=0x01100000||h.longword(8)!=0x56220000||
       h.longword(12)!=60||h.longword(16)!=3890||h.longword(20)!=0x8d1)return false;
    E022EpkSummary p;unsigned allocated=0;
    std::vector<std::uint8_t> buffer(65536);
    for(std::uint64_t at=24;at<size;){
        if(size-at<16||!read(at,buffer.data(),16))return false;
        E021Bytes b{buffer.data(),16,0};
        const auto n=b.longword(0),op=b.longword(4),arg=b.longword(8),keys=b.longword(12);
        if(n<16||n>buffer.size()||n>size-at||(n&3))return false;
        if(!read(at+16,buffer.data()+16,n-16))return false;
        b.size=n;++p.packets;p.maxPacket=std::max(p.maxPacket,n);
        if(p.packets<=4){
            constexpr unsigned order[]={2,17,18,19};
            if(op!=order[p.packets-1])return false;
        }
        if(op==2){
            E022FontWords font{};
            if(p.packets!=1||!decodeE022FontPacket(b,font))return false;
            ++p.fontPackets;
        }else if(op>=17&&op<=19){
            const auto slot=op-16,mask=1u<<slot;
            if(p.packets>4||(allocated&mask)||!e022ActorPacket(slot,n,arg,keys>>16,keys&65535))return false;
            unsigned bones=0;
            if(!e021EpkModel({buffer.data()+16,arg-16,0},keys>>16,keys&65535,n-arg,bones)||
               bones!=e022ActorShapes[slot-1].bones)return false;
            allocated|=mask;++p.modelPackets;
        }else if(op==0){
            if(allocated!=0x0e||arg!=2||keys||p.frames>=3888)return false;
            ++p.framePackets;p.frames+=arg;
            unsigned seen=0,subtitleEvents=0;
            for(unsigned q=16;q<n;){
                if(!b.span(q,8))return false;
                const auto len=b.longword(q),type=b.longword(q+4);
                if(len<8||(len&3)||len>n-q)return false;
                ++p.commands;
                if(type==0){if(len!=20||(seen&1))return false;seen|=1;}
                else if(type>=16&&type<=19){
                    const auto slot=type-16,mask=2u<<slot;
                    const unsigned bones=slot?e022ActorShapes[slot-1].bones:e022DragonPoseRecords;
                    if((seen&mask)||len!=8+12*bones)return false;
                    seen|=mask;++p.poseUpdates;
                }else if(type==1){
                    if(len<=8||len>256||++subtitleEvents>1)return false;
                    for(unsigned i=q+8;i<q+len;++i){const auto c=b.byte(i);if(c&&(c<32||c>126))return false;}
                    ++p.subtitles;
                }else if(type==2){if(len!=8||++subtitleEvents>1)return false;++p.clears;}
                else return false;
                q+=len;
            }
            if(seen!=31)return false;
        }else if(op==1){
            if(allocated!=0x0e||(arg!=0&&arg!=0xffffffffu)||keys||n==16||(n-16)%2)return false;
            ++p.audioPackets;p.audioEnds+=arg==0xffffffffu;p.pcmFrames+=(n-16)/2;
        }else return false;
        at+=n;
    }
    if(p.packets!=2257||p.framePackets!=1944||p.frames!=3888||p.audioPackets!=309||p.audioEnds!=4||
       p.pcmFrames!=856872||p.modelPackets!=3||p.fontPackets!=1||p.commands!=9752||p.poseUpdates!=7776||
       p.subtitles!=16||p.clears!=16||p.maxPacket!=34564)return false;
    out=p;return true;
}
}
