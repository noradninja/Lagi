#include "lagi/rbg_line_color_native_map.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <random>
#include <vector>
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);assert(f);
    std::vector<unsigned char> prg{std::istreambuf_iterator<char>(f),{}};
    std::vector<unsigned char> raw(0x81000);
    for(unsigned i=0;i<65536;++i)raw[i*4+3]=(i*17+5)&255;
    for(unsigned bank=0;bank<16;++bank)for(unsigned i=0;i<128;++i){
        auto p=0x060b0dd8-0x06054000+2*((i+bank*7)&127);
        raw[0x80000+256*bank+2*i]=prg.at(p);raw[0x80001+256*bank+2*i]=prg.at(p+1);
    }
    static lagi::RbgLineColorNativeMap map;
    lagi::RbgLineColorNativeMapPlan plan,repeat;
    lagi::RbgLineColorLookup lookup;
    unsigned admitted=0,rejected=0;std::uint64_t pixels=0;
    for(unsigned mode:{0u,1u})for(unsigned bank:{0u,4u,15u}){
        lagi::Vdp2LineColorState s{0x15200,0x12,0,std::uint16_t(mode<<12)};
        raw[0x2a400]=std::uint8_t(bank*128);raw[0x2a401]=std::uint8_t(bank>>1);
        for(unsigned start:{0u,0x1234ffc0u,0xffffffc0u})for(int dy:{-65536,-64,0,65536-64})for(int dx:{-32768,-64,64,32768})for(float inverse:{1.f,1.324f,2.f,2.75f}){
            auto c=lagi::captureRbgFixedCoefficient(start,std::uint32_t(dy),std::uint32_t(dx));
            assert(lagi::buildRbgLineColorLookup(raw.data(),s,c,inverse,lookup));
            const auto before=plan;
            if(!lagi::prepareRbgLineColorNativeMap(raw.data(),s,c,inverse,plan)){assert(plan==before);++rejected;continue;}
            assert(lagi::prepareRbgLineColorNativeMap(raw.data(),s,c,inverse,repeat)&&repeat==plan);
            lagi::renderRbgLineColorNativeMap(plan,map);++admitted;
            for(unsigned y=0;y<224;++y)for(unsigned sx=0;sx<352;++sx){
                const float centered=float(sx)+0.5f-176.f;
                volatile float product=centered*inverse;
                const int x=int(std::floor(176.f+product));
                assert(x==int(std::floor(std::fma(centered,inverse,176.f))));
                const auto affine=lookup[y];const unsigned relative=unsigned(std::floor(affine.r+affine.g*x));assert(relative<1024);
                auto word=unsigned(lookup[1024+relative].r);
                const auto idx=lagi::rbgFixedCoefficientIndex(c,y,x);
                const unsigned palette=((bank*128)|(raw[idx*4+3]&127))&(mode?2047:1023);
                const unsigned expected=(unsigned(raw[0x80000+2*palette])<<8)|raw[0x80001+2*palette];
                assert(word==(expected&32767));assert(map[y*352+sx]==lagi::packRbgLineColor(word));++pixels;
            }
        }
    }
    // Exact plan identity, including palette changes, must never reuse stale colors.
    lagi::Vdp2LineColorState s{0x15200,0x12,0,0x1000};auto c=lagi::captureRbgFixedCoefficient(0,65536,32768);
    raw[0x2a400]=0;raw[0x2a401]=4;
    assert(lagi::prepareRbgLineColorNativeMap(raw.data(),s,c,1,plan));
    for(unsigned i=0;i<128;++i)raw[0x80801+2*i]^=31;
    assert(lagi::prepareRbgLineColorNativeMap(raw.data(),s,c,1,repeat)&&!(repeat==plan));
    auto before=repeat;s.lcta|=0x80000000u;
    assert(!lagi::prepareRbgLineColorNativeMap(raw.data(),s,c,1,repeat)&&repeat==before);
    // Exercise the binary64 admission check against the prior fused oracle.
    std::mt19937 rng(0x352224);std::uniform_real_distribution<float> inv(0.0001f,3.f);
    unsigned projectionCases=0;
    for(unsigned i=0;i<20000;++i){float scale=inv(rng);for(unsigned sx=0;sx<352;++sx){
        const float centered=float(sx)+0.5f-176.f;
        const float fmaResult=std::fma(centered,scale,176.f);
        const float doubleResult=float(176.0+double(centered)*double(scale));
        assert(std::floor(fmaResult)==std::floor(doubleResult));++projectionCases;
    }}
    std::printf("PASS %u admitted maps, %u rejected, %llu exact pixels, %u projection checks\n",admitted,rejected,(unsigned long long)pixels,projectionCases);
}
