#include "lagi/vdp2_line_color.h"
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
static float4 samples[4]={{0,0,0,0},{0,0,0,0},{0,0,0,0},{0,0,0,0}};
static std::vector<unsigned char> raw(0x81000);
static lagi::RbgLineColorRows rows;
static lagi::RbgLineColorLookup lookup;
static unsigned rawReads=0,rowReads=0,lookupReads=0;
float4 tex2D(sampler2D id,float2 uv){
    if(id==6){++lookupReads;auto x=unsigned(std::floor(uv.x*1024)),y=unsigned(std::floor(uv.y*2));assert(x<1024&&y<2);auto c=lookup[y*1024+x];return {c.r,c.g,0,1};}
    if(id==5){++rowReads;auto x=unsigned(std::floor(uv.x*256));assert(x<256&&uv.y==0.5f);auto c=rows[x];return {float(c&255)/255.f,float((c>>8)&255)/255.f,float((c>>16)&255)/255.f,1};}
    if(id!=4)return samples[id];
    ++rawReads;
    const auto x=unsigned(std::floor(uv.x*512)),y=unsigned(std::floor(uv.y*258));
    assert(x<512&&y<258);
    const auto p=(y*512+x)*4;
    return {raw.at(p)/255.f,raw.at(p+1)/255.f,raw.at(p+2)/255.f,raw.at(p+3)/255.f};
}
using std::abs;using std::floor;using std::fmod;using std::min;
#define uniform
#define main shade
#include "rbg_ratio_composite_host.inc"
#undef main
static float3 color(unsigned w){return {float(w&31)/31,float((w>>5)&31)/31,float((w>>10)&31)/31};}
static unsigned word(float3 c){return unsigned(std::round(c.x*31))|(unsigned(std::round(c.y*31))<<5)|(unsigned(std::round(c.z*31))<<10);}
static float4 vec(const float* p){return {p[0],p[1],p[2],p[3]};}
static unsigned calc(unsigned a,unsigned b,unsigned add,unsigned ratio){unsigned out=0;for(unsigned i=0;i<3;++i){auto x=(a>>(5*i))&31,y=(b>>(5*i))&31;out|=(add?std::min(x+y,31u):(x*(31-ratio)+y*(ratio+1))/32)<<(5*i);}return out;}
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<unsigned char> prg((std::istreambuf_iterator<char>(f)),{});
    auto native=[&](unsigned a){auto i=a-0x6054000;return unsigned(prg.at(i))*256+prg.at(i+1);};
    for(unsigned i=0;i<128;++i){auto w=native(0x060b0dd8+2*i);raw[0x80800+2*i]=w>>8;raw[0x80801+2*i]=w&255;}
    for(unsigned i=0;i<65536;++i)raw[i*4+3]=(i*17+5)&255;
    raw[0x2a400]=0;raw[0x2a401]=4;
    lagi::Vdp2LineColorState s{0x15200,0x12,0,0x13b4};
    unsigned cases=0;constexpr float inverse=1.324f;
    for(unsigned start:{0u,0x1234ffc0u,0xffffffc0u})for(int dx:{-32768,-64,64,32768}){
        auto c=lagi::captureRbgFixedCoefficient(start,65536-64,std::uint32_t(dx));
        assert(lagi::buildRbgLineColorLookup(raw.data(),s,c,inverse,lookup));
        lagi::RbgLineColorUniforms u;float a[4]={float(start)/65536.f,1.f-1.f/1024.f,float(dx)/65536.f,0};
        assert(lagi::buildRbgLineColorUniforms(s,0x1a,2,0x1111,0,a,a,inverse,u));
        for(unsigned y=0;y<224;y+=3)for(unsigned sx:{0u,1u,89u,175u,176u,262u,350u,351u})for(unsigned sp:{0u,2u,3u,5u})for(unsigned add:{0u,1u})for(unsigned visible:{0u,1u})for(unsigned ratio:{0u,13u,31u}){
            const float2 uv{(float(sx)+0.5f)/352.f,(float(y)+0.5f)/224.f};
            samples[0]=float4(color(0x421),sp?1.f:0.f);samples[1]=float4(color(0x14a5),float(visible));
            samples[2]=float4(0,float(add?3:2)/255,float(ratio)/255,float(sp)/255);
            rawReads=rowReads=lookupReads=0;
            auto out=shade(uv,0,1,2,6,{1,1,1,3},float4(color(0x71),1),{0,float(ratio),float(add),3},vec(u.address),vec(u.rotation));
            const bool wins=visible&&sp<3;
            assert(rawReads==0&&rowReads==0&&lookupReads==(wins?2u:0u));
            if(wins){int x=int(std::floor(176.f+(float(sx)+0.5f-176.f)*inverse));auto idx=lagi::rbgFixedCoefficientIndex(c,y,x);unsigned lc=native(0x060b0dd8+2*(raw[idx*4+3]&127));assert(word(out.rgb)==calc(0x14a5,lc,add,ratio));}
            else {auto baseline=shade(uv,0,1,2,4,{1,1,1,3},float4(color(0x71),1),{0,float(ratio),float(add),0},vec(u.address),vec(u.rotation));assert(word(out.rgb)==word(baseline.rgb));}
            ++cases;
        }
    }
    printf("PASS %u production shader lookup cases, exact RGB555 and fetch priority\n",cases);
}
