#include "lagi/rbg_line_color_native_map.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
struct float2 {float x,y;float2(float a,float b):x(a),y(b){}};
struct float3 {float x,y,z;float3(float a,float b,float c):x(a),y(b),z(c){}};
float3 operator*(float3 a,float b){return {a.x*b,a.y*b,a.z*b};}
float3 operator/(float3 a,float b){return a*(1/b);}
float3 operator+(float3 a,float b){return {a.x+b,a.y+b,a.z+b};}
float3 operator+(float3 a,float3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
float3 floor(float3 a){return {std::floor(a.x),std::floor(a.y),std::floor(a.z)};}
struct float4 {float x,y,z,w,a,g,b;float2 xy;float3 rgb;
    float4(float q,float r,float s,float t):x(q),y(r),z(s),w(t),a(t),g(r),b(s),xy(q,r),rgb(q,r,s){}
    float4(float3 c,float t):float4(c.x,c.y,c.z,t){}
};
float4 operator*(float4 a,float b){return {a.x*b,a.y*b,a.z*b,a.w*b};}
float4 operator+(float4 a,float b){return {a.x+b,a.y+b,a.z+b,a.w+b};}
float4 floor(float4 a){return {std::floor(a.x),std::floor(a.y),std::floor(a.z),std::floor(a.w)};}
float3 min(float3 a,float b){return {std::min(a.x,b),std::min(a.y,b),std::min(a.z,b)};}
float2 operator*(float2 a,float2 b){return {a.x*b.x,a.y*b.y};}
using sampler2D=unsigned;
static float4 samples[3]={{0,0,0,0},{0,0,0,0},{0,0,0,0}};
static lagi::RbgLineColorLookup lookup;
static lagi::RbgLineColorNativeMap map;
static unsigned lookupReads{},mapReads{};
float4 tex2D(sampler2D id,float2 uv){
    if(id==3){++lookupReads;auto x=unsigned(std::floor(uv.x*1024)),y=unsigned(std::floor(uv.y*2));assert(x<1024&&y<2);auto c=lookup[y*1024+x];return {c.r,c.g,0,1};}
    if(id==4){++mapReads;auto x=unsigned(std::floor(uv.x*352)),y=unsigned(std::floor(uv.y*224));assert(x<352&&y<224);auto c=map[y*352+x];return {float(c&255)/255.f,float((c>>8)&255)/255.f,float((c>>16)&255)/255.f,1};}
    assert(id<3);return samples[id];
}
using std::abs;using std::floor;using std::fmod;using std::min;
#define uniform
#define main shade
#include "rbg_ratio_composite_host.inc"
#undef main
#define main shadeMap
#include "rbg_line_map_composite_host.inc"
#undef main
static float3 color(unsigned w){return {float(w&31)/31,float((w>>5)&31)/31,float((w>>10)&31)/31};}
static unsigned word(float3 c){return unsigned(std::round(c.x*31))|(unsigned(std::round(c.y*31))<<5)|(unsigned(std::round(c.z*31))<<10);}
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);assert(f);std::vector<unsigned char> prg{std::istreambuf_iterator<char>(f),{}};
    std::vector<unsigned char> raw(0x81000);
    for(unsigned i=0;i<65536;++i)raw[i*4+3]=(i*17+5)&255;
    for(unsigned i=0;i<128;++i){auto p=0x060b0dd8-0x06054000+2*i;raw[0x80800+2*i]=prg.at(p);raw[0x80801+2*i]=prg.at(p+1);}
    raw[0x2a401]=4;lagi::Vdp2LineColorState s{0x15200,0x12,0,0x13b4};
    std::uint64_t cases=0;
    for(unsigned start:{0u,0xffffffc0u})for(int dx:{-32768,32768})for(float inverse:{1.f,1.324f,2.75f}){
        auto c=lagi::captureRbgFixedCoefficient(start,65536-64,std::uint32_t(dx));
        assert(lagi::buildRbgLineColorLookup(raw.data(),s,c,inverse,lookup));
        assert(lagi::buildRbgLineColorNativeMap(raw.data(),s,c,inverse,map));
        for(unsigned y=0;y<544;++y)for(unsigned x=0;x<960;++x){
            const float2 uv{(float(x)+0.5f)/960.f,(float(y)+0.5f)/544.f};
            const unsigned sp=(x+y)%6,visible=(x/6+y)%2,add=(x/12+y)%2,ratio=(x/24+y)%32;
            samples[0]=float4(color((x*17+y*3)&32767),sp?1.f:0.f);
            samples[1]=float4(color((x*3+y*19)&32767),float(visible));
            samples[2]=float4(0,float(add?3:2)/255,float(ratio)/255,float(sp)/255);
            lookupReads=mapReads=0;
            auto old=shade(uv,0,1,2,3,{960.f/1024.f,1,1,3},float4(color(0x71),1),{0,float(ratio),float(add),3},{0,0,0,0},{0,0,0,inverse});
            auto next=shadeMap(uv,0,1,2,4,{960.f/1024.f,1,1,3},float4(color(0x71),1),{0,float(ratio),float(add),4});
            const bool wins=visible&&sp<3;
            assert(word(old.rgb)==word(next.rgb)&&old.a==next.a);
            assert(lookupReads==(wins?2u:0u)&&mapReads==(wins?1u:0u));++cases;
        }
    }
    std::printf("PASS %llu final-resolution shader parity cases and exact fetch counts\n",(unsigned long long)cases);
}
