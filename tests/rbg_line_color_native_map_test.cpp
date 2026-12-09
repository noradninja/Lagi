#include "lagi/rbg_line_color_native_map.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);assert(f);
    std::vector<unsigned char> prg{std::istreambuf_iterator<char>(f),{}};
    std::vector<unsigned char> raw(0x81000);
    auto native=[&](unsigned a){auto i=a-0x6054000;return unsigned(prg.at(i))*256+prg.at(i+1);};
    for(unsigned i=0;i<65536;++i)raw[i*4+3]=(i*17+5)&255;
    for(unsigned bank=0;bank<16;++bank)for(unsigned i=0;i<128;++i){
        const auto rgb=native(0x060b0dd8+2*((i+bank*7)&127));
        raw[0x80000+256*bank+2*i]=rgb>>8;raw[0x80001+256*bank+2*i]=rgb&255;
    }
    static lagi::RbgLineColorNativeMap map;
    lagi::RbgLineColorLookup lookup;
    unsigned accepted=0,rejected=0;std::uint64_t pixels=0;
    for(unsigned mode:{0u,1u})for(unsigned bank:{0u,4u,15u}){
        lagi::Vdp2LineColorState s{0x15200,0x12,0,std::uint16_t(mode<<12)};
        raw[0x2a400]=std::uint8_t(bank*128);raw[0x2a401]=std::uint8_t(bank>>1);
        for(unsigned start:{0u,0x1234ffc0u,0xffffffc0u})for(int dy:{-65536,-64,0,65536-64})for(int dx:{-32768,-64,64,32768})for(float inverse:{1.f,1.324f,2.f,2.75f}){
            auto c=lagi::captureRbgFixedCoefficient(start,std::uint32_t(dy),std::uint32_t(dx));
            assert(lagi::buildRbgLineColorLookup(raw.data(),s,c,inverse,lookup));
            map.fill(0xdeadbeef);
            if(!lagi::buildRbgLineColorNativeMap(raw.data(),s,c,inverse,map)){
                ++rejected;for(auto p:map)assert(p==0xdeadbeef);continue;
            }
            ++accepted;
            for(unsigned y=0;y<224;++y)for(unsigned sx=0;sx<352;++sx){
                const int x=int(std::floor(176.f+(float(sx)+0.5f-176.f)*inverse));
                const auto affine=lookup[y];
                const unsigned relative=unsigned(std::floor(affine.r+affine.g*x));assert(relative<1024);
                const unsigned word=unsigned(lookup[1024+relative].r);
                const auto idx=lagi::rbgFixedCoefficientIndex(c,y,x);
                const unsigned selector=raw[idx*4+3]&127;
                const unsigned palette=((bank*128)|selector)&(mode?2047:1023);
                const unsigned expected=(unsigned(raw[0x80000+2*palette])<<8)|raw[0x80001+2*palette];
                assert(word==(expected&32767));
                const auto out=map[y*352+sx];assert(out==lagi::packRbgLineColor(word));
                for(unsigned ch=0;ch<3;++ch)assert(unsigned(std::round(float((out>>(8*ch))&255)*31.f/255.f))==((word>>(5*ch))&31));
                ++pixels;
            }
        }
    }
    assert(accepted>0);const auto before=map;
    lagi::Vdp2LineColorState s{0x15200,0x12,0,0};auto c=lagi::captureRbgFixedCoefficient(0,65536,32768);
    assert(!lagi::buildRbgLineColorNativeMap(nullptr,s,c,1,map)&&map==before);
    assert(!lagi::buildRbgLineColorNativeMap(raw.data(),s,c,4,map)&&map==before);
    assert(!lagi::buildRbgLineColorNativeMap(raw.data(),s,{},1,map)&&map==before);
    s.lcta|=0x80000000u;assert(!lagi::buildRbgLineColorNativeMap(raw.data(),s,c,1,map)&&map==before);
    s.lcta&=0x7fffffffu;s.ramctl=0x2000;assert(!lagi::buildRbgLineColorNativeMap(raw.data(),s,c,1,map)&&map==before);
    std::printf("PASS %u native maps, %u conservative fallbacks, %llu exact RGB555 pixels\n",accepted,rejected,(unsigned long long)pixels);
}
