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
float3 min(float3 a,float b){return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};}
float2 operator*(float2 a,float2 b){return {a.x*b.x,a.y*b.y};}
using sampler2D=unsigned;
static float4 samples[4]={{0,0,0,0},{0,0,0,0},{0,0,0,0},{0,0,0,0}};
static std::vector<unsigned char> raw(0x81000);
static lagi::RbgLineColorRows rows;
static unsigned rawReads=0,rowReads=0;
float4 tex2D(sampler2D id,float2 uv){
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
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<unsigned char> prg((std::istreambuf_iterator<char>(f)),{});
    auto native=[&](unsigned a){auto i=a-0x6054000;return unsigned(prg.at(i))*256+prg.at(i+1);};
    for(unsigned i=0;i<256;++i){auto w=native(0x060b0dd8+2*i);raw[0x80800+2*i]=w>>8;raw[0x80801+2*i]=w&255;}
    raw[0x2a400]=0;raw[0x2a401]=4;
    lagi::Vdp2LineColorState s{0x15200,0x12,0,0x13b4};float a[4]={100,1,0,0},b[4]={96,-1,0,0};lagi::RbgLineColorUniforms u;
    unsigned cases=0;
    for(unsigned mode=0;mode<3;++mode){
        assert(lagi::buildRbgLineColorUniforms(s,0x1a,mode,0x1111,1,a,b,1,u));
        for(unsigned y=0;y<224;y++){
            const unsigned idx=unsigned(int(std::floor(u.rotation[0]+u.rotation[1]*y)))&65535u;
            auto pos=(unsigned(u.address[3])+idx*4)&0x7ffffu;raw[pos+3]=(y*17)&255;
        }
        assert(lagi::buildRbgLineColorRows(raw.data(),s,u,rows));
        for(unsigned y=0;y<224;y++)for(unsigned sx:{0u,175u,351u})for(unsigned sp:{0u,2u,3u,5u})for(unsigned add:{0u,1u})for(unsigned visible:{0u,1u})for(unsigned ratio:{0u,13u,31u}){
            float2 uv{(float(sx)+0.5f)/352.f,(float(y)+0.5f)/224.f};
            samples[0]=float4(color(0x421),sp?1.f:0.f);samples[1]=float4(color(0x14a5),float(visible));
            samples[2]=float4(0,float(add?3:2)/255,float(ratio)/255,float(sp)/255);
            rawReads=rowReads=0;
            auto old=shade(uv,0,1,2,4,{1,1,1,3},float4(color(0x71),1),{0,float(ratio),float(add),1},vec(u.address),vec(u.rotation));
            const bool wins=visible&&sp<3;assert(rawReads==(wins?3u:0u)&&rowReads==0);
            rawReads=rowReads=0;
            auto next=shade(uv,0,1,2,5,{1,1,1,3},float4(color(0x71),1),{0,float(ratio),float(add),2},vec(u.address),vec(u.rotation));
            assert(word(next.rgb)==word(old.rgb)&&next.a==old.a);assert(rawReads==0&&rowReads==(wins?1u:0u));++cases;
        }
    }
    printf("PASS %u production shader row/raw parity cases and fetch counts\n",cases);
}
