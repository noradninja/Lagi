#include <cstdint>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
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
static std::uint32_t rows[256]{};
static unsigned legacyReads=0,specialReads=0,decisionReads=0;
float4 tex2D(sampler2D id,float2 uv) {
    if(id==3 || id==4) {
        if(id==3)++legacyReads;else ++specialReads;
        const auto x=unsigned(std::floor(uv.x*256.f));
        assert(x<224 && uv.y==0.5f);
        const auto c=rows[x];
        return {float(c&255)/255.f,float((c>>8)&255)/255.f,float((c>>16)&255)/255.f,1};
    }
    assert(id<3);
    if(id==2)++decisionReads;
    return samples[id];
}
using std::abs;using std::floor;using std::fmod;using std::min;
#define uniform
#define main shadeLegacy
#include "rbg_ratio_composite_host.inc"
#undef main
#define main shadeRows
#include "rbg_line_row_composite_host.inc"
#undef main
static float3 color(unsigned w){return {float(w&31)/31,float((w>>5)&31)/31,float((w>>10)&31)/31};}
static unsigned expand5(unsigned x){return (x<<3)|(x>>2);}
int main() {
    std::uint64_t cases=0;
    for(unsigned pattern=0;pattern<8;++pattern) {
        for(unsigned i=0;i<224;++i) {
            const unsigned c=(i*311+pattern*691)&32767;
            rows[i]=0xff000000u|(expand5((c>>10)&31)<<16)|(expand5((c>>5)&31)<<8)|expand5(c&31);
        }
        for(unsigned y=0;y<544;++y)for(unsigned x=0;x<960;++x) {
            const float2 uv{(float(x)+0.5f)/960.f,(float(y)+0.5f)/544.f};
            const unsigned code=(x+7*y+pattern*13)&255;
            const unsigned sp=(x/3+y+pattern)&7,rp=(x/7+y+pattern)&7;
            const unsigned ratio=(x/13+y+pattern)&31,add=(x/19+y)&1;
            const unsigned decisionMode=(x/17+y+pattern)&3;
            const bool visible=((x/5+y)&1)!=0,enabled=((x/11+y+pattern)&1)!=0;
            samples[0]=float4(color((x*17+y*3+pattern)&32767),float(code)/255.f);
            samples[1]=float4(color((x*3+y*19+pattern*17)&32767),float(visible));
            samples[2]=float4(0,float(decisionMode)/255.f,float((ratio+pattern)&31)/255.f,float(sp)/255.f);
            const float4 geometry{960.f/1024.f,1.f,float(enabled),float(rp)};
            const float4 back{color((x+y*7+pattern)&32767),1};
            const float4 state{0,float(ratio),float(add),2};
            legacyReads=specialReads=decisionReads=0;
            const auto old=shadeLegacy(uv,0,1,2,3,geometry,back,state,{0,0,0,0},{0,0,0,1});
            const auto oldDecisionReads=decisionReads;decisionReads=0;
            const auto next=shadeRows(uv,0,1,2,4,geometry,back,state);
            const bool wins=enabled&&visible&&rp>(code>=128?sp:0u);
            assert(old.x==next.x&&old.y==next.y&&old.z==next.z&&old.a==next.a);
            assert(legacyReads==unsigned(wins)&&specialReads==legacyReads);
            assert(decisionReads==oldDecisionReads&&decisionReads==unsigned(code>=128));
            ++cases;
        }
    }
    std::printf("PASS %llu final-resolution exact scanline specialization comparisons and fetch counts\n",(unsigned long long)cases);
}
