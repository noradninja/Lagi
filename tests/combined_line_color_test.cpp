#include "lagi/vdp2_line_color.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
struct float2 {float x,y;float2(float a,float b):x(a),y(b){}};
struct float3 {float x,y,z;float3(float a):x(a),y(a),z(a){}
    float3(float a,float b,float c):x(a),y(b),z(c){}};
float3 operator*(float3 a,float b){return {a.x*b,a.y*b,a.z*b};}
float3 operator/(float3 a,float b){return a*(1/b);}
float3 operator+(float3 a,float b){return {a.x+b,a.y+b,a.z+b};}
float3 operator+(float3 a,float3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
float3 floor(float3 a){return {std::floor(a.x),std::floor(a.y),std::floor(a.z)};}
float3 min(float3 a,float b){return {std::min(a.x,b),std::min(a.y,b),std::min(a.z,b)};}
struct float4 {float x,y,z,w,a,g,b;float2 xy;float3 rgb,yzw;
    float4(float q,float r,float s,float t):x(q),y(r),z(s),w(t),a(t),g(r),b(s),xy(q,r),rgb(q,r,s),yzw(r,s,t){}
    float4(float3 c,float t):float4(c.x,c.y,c.z,t){}
};
float4 operator*(float4 a,float b){return {a.x*b,a.y*b,a.z*b,a.w*b};}
float4 operator+(float4 a,float b){return {a.x+b,a.y+b,a.z+b,a.w+b};}
float4 floor(float4 a){return {std::floor(a.x),std::floor(a.y),std::floor(a.z),std::floor(a.w)};}
float2 operator*(float2 a,float2 b){return {a.x*b.x,a.y*b.y};}
using sampler2D=unsigned;
static float4 samples[6]={{0,0,0,0},{0,0,0,0},{0,0,0,0},{0,0,0,0},{0,0,0,0},{0,0,0,0}};
static std::vector<unsigned char> raw(0x81000);
static unsigned rawReads=0;
float4 tex2D(sampler2D id,float2 uv){
    if(id!=4)return samples[id];
    ++rawReads;
    const auto x=unsigned(std::floor(uv.x*512)),y=unsigned(std::floor(uv.y*258));
    assert(x<512&&y<258);
    const auto p=(y*512+x)*4;
    return {raw.at(p)/255.f,raw.at(p+1)/255.f,raw.at(p+2)/255.f,raw.at(p+3)/255.f};
}
using std::abs;using std::floor;using std::fmod;using std::min;
#define uniform
#define main shadeWorld
#include "rbg_ratio_composite_host.inc"
#undef main
struct Discard {};
#define discard throw Discard{}
#define LAGI_VDP2_UI_PRIORITY 1
#define LAGI_UI_DITHER 0
#define LAGI_DITHER_LOOKUP 0
#define LAGI_NBG1_DOT_PASS 0
#define main shadeOpaque
#include "nbg1_dot_host.inc"
#undef main
#undef LAGI_NBG1_DOT_PASS
#define LAGI_NBG1_DOT_PASS 1
#define main shadeSelected
#include "nbg1_dot_host.inc"
#undef main
static float3 color(unsigned w){return {float(w&31)/31,float((w>>5)&31)/31,float((w>>10)&31)/31};}
static unsigned word(float3 c){return unsigned(std::round(c.x*31))|(unsigned(std::round(c.y*31))<<5)|(unsigned(std::round(c.z*31))<<10);}
static unsigned add(unsigned a,unsigned b){unsigned c=0;for(unsigned shift=0;shift<15;shift+=5)c|=std::min(((a>>shift)&31)+((b>>shift)&31),31u)<<shift;return c;}
static float4 vec(const float* p){return {p[0],p[1],p[2],p[3]};}
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<unsigned char> prg((std::istreambuf_iterator<char>(f)),{});
    auto native=[&](unsigned a){auto i=a-0x6054000;return unsigned(prg.at(i))*256+prg.at(i+1);};
    for(unsigned i=0;i<256;++i){auto w=native(0x060b0dd8+2*i);raw[0x80800+2*i]=w>>8;raw[0x80801+2*i]=w&255;}
    raw[0x2a400]=0;raw[0x2a401]=4;
    lagi::Vdp2LineColorState s{0x15200,0x12,0,0x13b4};
    float a[4]={32,1,0,0},b[4]={96,-1,0,0};lagi::RbgLineColorUniforms u;
    assert(lagi::buildRbgLineColorUniforms(s,0x1a,2,0x1111,0,a,b,1,u));
    std::uint16_t normal=0;assert(lagi::readCombinedNbg1LineColor(raw.data(),s,0x1a,normal));
    assert(normal==native(0x060b0dd8));
    // Gate exhaustive low-six-bit states; only RBG0 and the exact observed
    // combined state are accepted, never NBG0 sharing the raw sampler.
    for(unsigned flags=0;flags<64;++flags)for(unsigned bg=0;bg<64;++bg){
        s.lnclen=flags;
        assert(lagi::buildRbgLineColorUniforms(s,bg,2,0x1111,0,a,b,1,u)==
            ((flags==16||(flags==18&&(bg&2)))&&(bg&0x11)==0x10));
    }
    s.lnclen=18;s.lcta|=0x80000000u;
    assert(!lagi::buildRbgLineColorUniforms(s,0x1a,2,0x1111,0,a,b,1,u));s.lcta&=0x7fffffffu;
    assert(lagi::buildRbgLineColorUniforms(s,0x1a,2,0x1111,0,a,b,1,u));
    unsigned cases=0,legacy=0;
    for(unsigned y:{0u,112u,223u})for(unsigned i=0;i<128;++i)for(unsigned sign:{0u,128u})
    for(unsigned sp=0;sp<8;++sp)for(unsigned visible:{0u,1u})for(unsigned material:{0u,128u,255u}) {
        const unsigned sc=(0x421+i*17)&32767,rc=0x14a5,bc=0x71,nc=(0x5a5+i*59)&32767;
        raw[4*(32+y)+3]=i|sign;
        samples[0]=float4(color(sc),sp?1.f:0.f);
        samples[1]=float4(color(rc),visible?1.f:0.f);
        samples[2]=float4(0,float(sp==4?3:1)/255,13.f/255,float(sp)/255);
        samples[5]=float4(color(nc),material/255.f);
        float2 uv{0.5f,(float(y)+0.5f)/224.f};
        rawReads=0;
        auto world=shadeWorld(uv,0,1,2,4,{1,1,1,3},float4(color(bc),1),{0,0,1,1},vec(u.address),vec(u.rotation));
        const bool rbgWins=visible&&sp<3;
        const unsigned worldExpected=rbgWins?add(rc,native(0x060b0dd8+2*i)):sp?(sp==4?add(sc,visible?rc:bc):sc):bc;
        assert(word(world.rgb)==worldExpected&&rawReads==(rbgWins?3u:0u));
        float4 position{1,1,0,0},geom{1,1,6,0},size{1,1,1,1};
        float4 line{-1.f,float(normal&31u),float((normal>>5)&31u),float((normal>>10)&31u)};
        auto output=world;unsigned draws=0;
        try{output=shadeOpaque(uv,position,5,0,2,geom,size);++draws;}catch(Discard&){}
        try{output=shadeSelected(uv,position,5,0,2,geom,line,size);++draws;}catch(Discard&){}
        const bool nbgWins=sp<6&&material!=0;
        const unsigned want=nbgWins?(material==128?add(nc,normal):nc):worldExpected;
        assert(word(output.rgb)==want&&output.a==1&&draws==unsigned(nbgWins));++cases;
        // Existing selected-dot modes leave RGB untouched and emit the
        // requested blend alpha; GXM's legacy blend states are unchanged.
        for(float alpha:{1.f,0.5f,0.f}){
            bool drawn=false;
            try{auto p=shadeSelected(uv,position,5,0,2,geom,{alpha,0,0,0},size);
                drawn=true;assert(word(p.rgb)==nc&&p.a==alpha);}catch(Discard&){}
            assert(drawn==(sp<6&&material==128));++legacy;
        }
    }
    std::printf("PASS %u combined shader cases, %u legacy selected-dot cases, 4096 gate cases\n",cases,legacy);
}
