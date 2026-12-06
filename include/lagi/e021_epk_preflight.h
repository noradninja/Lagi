#pragma once
#include "lagi/e021_scene_preflight.h"
#include "lagi/e021_stream_font.h"
#include <cstring>
namespace lagi {
struct E021EpkSummary {
    unsigned packets{},framePackets{},frames{},audioPackets{},modelPackets{},fontPackets{},commands{},poseUpdates{},inactiveUpdates{},subtitles{},clears{},deletions{},liveMask{},maxPacket{};
    std::uint64_t pcmFrames{};
};
// Validate the portions consumed by the shared native hierarchy/pose decoder.
// The scene uses 4bpp bank/LUT textures and one untextured polygon.
inline bool e021EpkModel(const E021Bytes& m,unsigned hierarchy,unsigned pose,unsigned textureBytes,unsigned& bones){
    if(!m.span(hierarchy,4)||!m.span(pose,4)||!textureBytes)return false;
    const auto root=m.longword(hierarchy),poseOffset=m.longword(pose);
    if(!root||!poseOffset)return false;
    std::vector<unsigned> pending{root},seen;
    unsigned quads=0;
    while(!pending.empty()){
        auto n=pending.back();pending.pop_back();
        if(!m.span(n,12)||seen.size()>=64||std::find(seen.begin(),seen.end(),n)!=seen.end())return false;
        seen.push_back(n);const auto mesh=m.longword(n),child=m.longword(n+4),next=m.longword(n+8);
        if(next)pending.push_back(next);
        if(child)pending.push_back(child);
        if(!mesh)continue;
        if(!m.span(mesh,12))return false;
        const auto vertices=m.longword(mesh+4),vertexOffset=m.longword(mesh+8);
        if(vertices>65536||!m.span(vertexOffset,vertices*6u))return false;
        auto q=mesh+12;
        for(;;){
            if(!m.span(q,8))return false;
            if(!(m.word(q)|m.word(q+2)|m.word(q+4)|m.word(q+6)))break;
            if(++quads>4096||!m.span(q,20))return false;
            for(unsigned i=0;i<4;++i)if(m.word(q+i*2)>=vertices)return false;
            const auto lighting=(m.word(q+8)>>8)&3,ctrl=m.word(q+10)&15,mode=(m.word(q+12)>>3)&7;
            constexpr unsigned extra[]={0,8,48,24};
            if(!m.span(q,20+extra[lighting])||(lighting!=0&&lighting!=3))return false;
            if(ctrl==2){
                const auto src=m.word(q+16)*8u,color=m.word(q+14)*8u,size=m.word(q+18),w=(size&0x3f00)>>5,h=size&255;
                if(mode>1||!w||!h||src>textureBytes||w*h/2>textureBytes-src)return false;
                if(mode==1&&(color>textureBytes||32>textureBytes-color))return false;
            }else if(ctrl!=4||mode!=0||m.word(q+18)!=0)return false;
            q+=20+extra[lighting];
        }
    }
    if(!quads||!m.span(poseOffset,seen.size()*36))return false;
    bones=unsigned(seen.size());return true;
}
// Read-at admission is bounded to one packet (64 KiB), not the whole EPK.
// No runtime mutations, no second interpreter, no acceptance of unknown opcodes.
// Reader signature bool(offset, destination, bytes), exact read or false.
template<class Read>bool preflightE021Epk(std::uint64_t size,Read read,E021EpkSummary& out){
    if(size!=5850808)return false; // supplied English Disc1 revision
    std::array<std::uint8_t,24> header{};
    if(!read(0,header.data(),header.size()))return false;
    E021Bytes h{header.data(),header.size(),0};
    if(h.longword(0)!=24||h.byte(4)!=1||h.byte(5)!=16||h.longword(8)!=0x56220000||h.longword(12)!=60||h.longword(16)!=6900)return false;
    E021EpkSummary p;std::array<unsigned,16> bones{};
    std::vector<std::uint8_t> buffer(65536);
    for(std::uint64_t at=24;at<size;){
        if(size-at<16||!read(at,buffer.data(),16))return false;
        E021Bytes b{buffer.data(),16,0};const auto n=b.longword(0),op=b.longword(4),arg=b.longword(8),keys=b.longword(12);
        if(n<16||n>buffer.size()||n>size-at||(n&3))return false;
        if(!read(at+16,buffer.data()+16,n-16))return false;
        b.size=n;++p.packets;p.maxPacket=std::max(p.maxPacket,n);
        if(op==0){
            if(arg!=2||keys||p.frames>6898-arg)return false;
            ++p.framePackets;p.frames+=arg;
            unsigned camera=0;
            for(unsigned q=16;q<n;){
                if(!b.span(q,8))return false;
                const auto len=b.longword(q),type=b.longword(q+4);
                if(len<8||(len&3)||len>n-q)return false;
                ++p.commands;
                if(type==0){if(len!=20||++camera!=1)return false;}
                else if(type==1){
                    if(len<=8||len>256)return false;
                    for(unsigned i=q+8;i<q+len;++i){const auto c=b.byte(i);if(c&& (c<32||c>126))return false;}
                    ++p.subtitles;
                }else if(type==2){if(len!=8)return false;++p.clears;}
                else if(type>=16&&type<32){
                    const auto count=bones[type-16];
                    if(len<20||(len-8)%12||(len-8)/12>64)return false;
                    if(count){if(len!=8+count*12)return false;++p.poseUpdates;}
                    else{if((type!=16&&type!=17)||len!=392)return false;++p.inactiveUpdates;}
                }else if(type>=32&&type<48){
                    auto& count=bones[type-32];if(len!=8||!count)return false;
                    count=0;p.liveMask&=~(1u<<(type-32));++p.deletions;
                }else return false;
                q+=len;
            }
            if(camera!=1)return false;
        }else if(op==1){
            if((arg!=0&&arg!=0xffffffffu)||keys||n==16||(n-16)%2)return false;
            ++p.audioPackets;p.pcmFrames+=(n-16)/2;
        }else if(op==2){
            E021FontWords font{};
            if(p.packets!=1||!decodeE021FontPacket(b.data,b.size,0,font))return false;
            ++p.fontPackets;
        }else if(op>=16&&op<32){
            if(arg<=16||arg>=n||bones[op-16])return false;
            E021Bytes m{buffer.data()+16,arg-16,0};unsigned count=0;
            if(!e021EpkModel(m,keys>>16,keys&65535,n-arg,count))return false;
            bones[op-16]=count;p.liveMask|=1u<<(op-16);++p.modelPackets;
        }else return false;
        at+=n;
    }
    if(p.packets!=3714||p.frames!=6898||p.framePackets!=3449||p.audioPackets!=247||p.pcmFrames!=690074||p.modelPackets!=17||p.fontPackets!=1||p.commands!=23679||p.subtitles!=13||p.clears!=13||p.deletions!=14||p.inactiveUpdates!=3446||p.liveMask!=0x400c)return false;
    out=p;return true;
}
}
