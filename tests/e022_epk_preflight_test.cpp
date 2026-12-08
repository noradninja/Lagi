#include "lagi/e022_epk_preflight.h"
#include <cassert>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
int main(int argc,char** argv){
    assert(argc==2);
    std::ifstream in(argv[1],std::ios::binary);
    assert(in);
    std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(in),{}};
    auto check=[&](bool expected){
        lagi::E022EpkSummary summary{};summary.frames=99;
        auto read=[&](std::uint64_t at,void* dst,std::size_t n){
            assert(n<=65536);
            if(at>bytes.size()||n>bytes.size()-at)return false;
            std::memcpy(dst,bytes.data()+at,n);return true;
        };
        assert(lagi::preflightE022Epk(bytes.size(),read,summary)==expected);
        if(expected)assert(summary.frames==3888&&summary.pcmFrames==856872);
        else assert(summary.frames==99);
    };
    check(true);
    auto corrupt=[&](std::size_t at,std::uint8_t x){auto old=bytes.at(at);assert(old!=x);bytes[at]=x;check(false);bytes[at]=old;};
    corrupt(19,0); // total frames
    corrupt(24+17,20); // wrong subtitle glyph count
    corrupt(764+7,16); // forbidden slot-zero allocation
    corrupt(764+16+7,0xff); // invalid hierarchy pointer
    corrupt(85648+3,0); // invalid frame packet length
    corrupt(85648+11,0); // frame duration
    // Duplicate a pose opcode while preserving packet extent.
    std::size_t q=85648+16;
    while(bytes[q+7]!=17)q+=lagi::E021Bytes{bytes.data(),bytes.size(),0}.longword(q);
    corrupt(q+7,16);
    bytes.pop_back();check(false);
    assert(!lagi::e022ActorPacket(0,31796,14004,4,0x4c));
    assert(lagi::e022ActorPacket(1,31796,14004,4,0x4c));
    std::cout<<"E022 bounded preflight and malformed-data rejection: PASS\n";
}
