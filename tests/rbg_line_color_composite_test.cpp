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
#define main shade
#include "rbg_ratio_composite_host.inc"
#undef main
static float3 color(unsigned w){return {float(w&31)/31,float((w>>5)&31)/31,float((w>>10)&31)/31};}
static unsigned word(float3 c){return unsigned(std::round(c.x*31))|(unsigned(std::round(c.y*31))<<5)|(unsigned(std::round(c.z*31))<<10);}
static unsigned add(unsigned a,unsigned b){unsigned c=0;for(unsigned shift=0;shift<15;shift+=5)c|=std::min(((a>>shift)&31)+((b>>shift)&31),31u)<<shift;return c;}
static unsigned ratio(unsigned a,unsigned b,unsigned r){unsigned c=0;for(unsigned shift=0;shift<15;shift+=5)c|=(((((a>>shift)&31)*(31-r)+((b>>shift)&31)*(r+1))>>5)<<shift);return c;}
static float4 vec(const float* p){return {p[0],p[1],p[2],p[3]};}
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<unsigned char> prg((std::istreambuf_iterator<char>(f)),{});
    auto native=[&](unsigned a){auto i=a-0x6054000;return unsigned(prg.at(i))*256+prg.at(i+1);};
    for(unsigned i=0;i<256;++i){auto w=native(0x060b0dd8+2*i);raw[0x80800+2*i]=w>>8;raw[0x80801+2*i]=w&255;}
    raw[0x2a400]=0;raw[0x2a401]=4;
    lagi::Vdp2LineColorState s{0x15200,16,0,0x13b4};
    float a[4]={32,1,0,0},b[4]={96,-1,0,0};lagi::RbgLineColorUniforms u;
    for(unsigned mode=0;mode<3;++mode){
        assert(lagi::buildRbgLineColorUniforms(s,0x1a,mode,0x1111,0x0100,a,b,1,u));
        assert(u.rotation[0]==(mode==1?96:32)&&u.address[3]==(mode==1?262144:0));
    }
    assert(!lagi::buildRbgLineColorUniforms(s,0x1b,2,0x1111,0,a,b,1,u));
    assert(!lagi::buildRbgLineColorUniforms(s,0x1a,3,0x1111,0,a,b,1,u));
    assert(!lagi::buildRbgLineColorUniforms(s,0x1a,2,0x1113,0,a,b,1,u));
    assert(!lagi::buildRbgLineColorUniforms(s,0x1a,2,0x1101,0,a,b,1,u));
    s.lnclen=48;assert(!lagi::buildRbgLineColorUniforms(s,0x1a,2,0x1111,0,a,b,1,u));s.lnclen=16;
    // Actual captured state, with NBG1's independent ordinary line color.
    s.lnclen=0x12;
    assert(lagi::buildRbgLineColorUniforms(s,0x1a,2,0x1111,0,a,b,1,u));
    std::uint16_t normal=0;
    assert(lagi::readCombinedNbg1LineColor(raw.data(),s,0x1a,normal));
    assert(normal==native(0x060b0dd8));
    assert(!lagi::buildRbgLineColorUniforms(s,0x18,2,0x1111,0,a,b,1,u));
    s.lcta|=0x80000000u;
    assert(!lagi::buildRbgLineColorUniforms(s,0x1a,2,0x1111,0,a,b,1,u));
    assert(!lagi::readCombinedNbg1LineColor(raw.data(),s,0x1a,normal));
    s.lcta&=0x7fffffffu;
    unsigned cases=0;
    for(float dx:{0.f,0.5f,-0.75f})for(float scale:{1.f,0.75f,1.25f}){
        a[2]=dx;assert(lagi::buildRbgLineColorUniforms(s,0x1a,2,0x1111,1,a,b,scale,u));
        for(unsigned y:{0u,1u,112u,223u})for(unsigned sx:{0u,1u,175u,176u,351u}){
            auto x=std::floor(176.f+(float(sx)+0.5f-176.f)*scale);
            auto idx=unsigned(static_cast<int>(std::floor(a[0]+a[1]*y+a[2]*x)))&65535u;
            auto pos=((dx==0?262144u:0u)+idx*4)&0x7ffffu;
            for(unsigned i=0;i<128;++i)for(unsigned sign:{0u,128u}){
                raw[pos+3]=i|sign;std::uint16_t expected=0;
                assert(lagi::readLineColorRgb555(raw.data(),s,y,i,expected));
                assert(expected==native(0x060b0dd8+2*i));
                // Distinct high/low-priority sprites, holes, additive and ratio.
                float2 uv{(float(sx)+0.5f)/352.f,(float(y)+0.5f)/224.f};
                for(unsigned sp:{0u,2u,3u,5u})for(unsigned addMode:{0u,1u})for(unsigned visible:{0u,1u}){
                    const unsigned sc=0x421,rc=0x14a5,bc=0x71;
                    samples[0]=float4(color(sc),sp?1.f:0.f);
                    samples[1]=float4(color(rc),visible?1.f:0.f);
                    samples[2]=float4(0,float(addMode?3:2)/255,13.f/255,float(sp)/255);
                    rawReads=0;
                    auto out=shade(uv,0,1,2,4,{1,1,1,3},float4(color(bc),1),{0,13,float(addMode),1},vec(u.address),vec(u.rotation));
                    const bool rbgWins=visible&&sp<3;
                    unsigned top=rbgWins?rc:sp?sc:bc;
                    unsigned second=rbgWins?expected:visible?rc:bc;
                    unsigned want=(rbgWins||sp)?(addMode?add(top,second):ratio(top,second,13)):bc;
                    assert(word(out.rgb)==want && out.a==1);
                    assert(rawReads==(rbgWins?3u:0u));++cases;
                }
            }
        }
    }
    // Inactive insertion must not read raw memory even when RBG wins.
    samples[0]=float4(color(0x421),0);samples[1]=float4(color(0x14a5),1);
    rawReads=0;auto out=shade({0.5f,0.5f},0,1,2,4,{1,1,1,3},float4(color(0x71),1),{0,13,1,0},vec(u.address),vec(u.rotation));
    assert(rawReads==0&&word(out.rgb)==add(0x14a5,0x71));
    unsigned legacy=0;
    // Non-line-color route must retain NBG0, ties and RAW second source.
    for(unsigned sp=0;sp<8;++sp)for(unsigned rp=0;rp<8;++rp)for(unsigned np=0;np<8;++np)
    for(unsigned present=0;present<8;++present)for(unsigned r=0;r<32;++r)
    for(unsigned addMode:{0u,1u})for(unsigned selected:{0u,1u}) {
        unsigned colors[4]={((legacy*37)^0x1234)&32767,((legacy*61)^0x3721)&32767,
            ((legacy*89)^0x5a7e)&32767,0x31f3};
        samples[0]=float4(color(colors[0]),(present&1)?1.f:0.f);
        samples[1]=float4(color(colors[1]),(present&2)?1.f:0.f);
        samples[2]=float4(0,float(selected?(addMode?3:2):1)/255,float(r)/255,float(sp)/255);
        samples[3]=float4(color(colors[2]),(present&4)?1.f:0.f);
        struct Layer {unsigned key,id;};
        Layer layers[4]={{(present&1)&&sp?sp*8+5:0,0},
            {(present&2)&&rp?rp*8+4:0,1},{(present&4)&&np?np*8+3:0,2},{1,3}};
        std::sort(layers,layers+4,[](Layer a,Layer b){return a.key>b.key;});
        unsigned expected=colors[layers[0].id];
        if(layers[0].id==1 || (layers[0].id==0 && selected)) {
            const unsigned second=colors[layers[1].id];
            expected=addMode?add(expected,second):ratio(expected,second,r);
        }
        rawReads=0;const auto result=shade({0.5f,0.5f},0,1,2,3,{1,1,1,float(rp)},
            float4(color(colors[3]),1),{float(np),float(r),float(addMode),0},{0,0,0,0},{0,0,0,0});
        assert(word(result.rgb)==expected && result.a==1 && !rawReads);++legacy;
    }
    std::printf("PASS %u line-color and %u unchanged non-line-color shader cases\n",cases,legacy);
}
