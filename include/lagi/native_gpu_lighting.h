#pragma once
#include "lagi/native_point_corner_exact.h"
#include "lagi/native_gpu_lighting_cases.h"
#include <cstddef>
#include <cmath>
#include <vector>
#include <cstring>

namespace lagi::gpu_light {
constexpr unsigned width=256,height=128,capacity=width*height/4;
constexpr unsigned synthetic=10,controls=synthetic+captureCount;
struct Vertex {
    float target[4],delta[4],normal[4],direction[4],base[4],column[3][4];
};
static_assert(sizeof(Vertex)==128 && offsetof(Vertex,column)==80);
constexpr unsigned offset(unsigned i){return (i/128)*2*width+(i%128)*2;}

// The upper left pixel center is interior to the triangle and coincides
// with the point center. Each 2x2 cell belongs to just one original corner.
inline void place(Vertex* stream,unsigned slot,const Vertex& v,bool triangle,unsigned pointSize=1) {
    unsigned count=triangle?3:1;
    const unsigned p=offset(slot);
    for(unsigned k=0;k<count;++k){
        auto& dst=stream[count*slot+k];
        dst=v;
        const float x=float(p%width)+(triangle?(k==1?2.f:0.f):0.5f*pointSize);
        const float y=float(p/width)+(triangle?(k==2?2.f:0.f):0.5f*pointSize);
        dst.target[0]=2.f*x/width-1.f;
        dst.target[1]=1.f-2.f*y/height;
    }
}
inline int unpack(std::uint32_t rgba,unsigned channel) {
    return int((rgba>>(channel*8+3))&31u);
}
inline bool covered(std::uint32_t rgba){return (rgba>>24)==255;}
inline float shade(int code){return float(code-16)/31.0f;}
inline int code(float shade){return int(std::lround(shade*31.f))+16;}

template<class State,class Authored>
inline bool make(Vertex& v,const State& l,const Authored& src,unsigned mode,
    const std::int16_t* falloff,const float xyz[3],const PreparedPointCornerBasis& basis) {
    v={};
    const auto* params=l.additionalPointParams;
    if(params[3]<0 || params[4]<0)return false;
    v.target[2]=float(params[3]);
    v.target[3]=float(params[4]);
    std::int32_t pos[3];
    for(unsigned k=0;k<3;++k)if(!std::isfinite(xyz[k]))return false;
    native_corner_view_position(xyz,l.additionalPointView,pos);
    for(unsigned k=0;k<3;++k) {
        const auto d=std::int64_t(params[k])-pos[k];
        // Only exactly representable input words. Overflow/wide sources
        // are CPU-owned for the entire polygon.
        if(d< -16777216 || d>16777216)return false;
        v.delta[k]=float(d);
        v.normal[k]=float(src.normal[k]);
        v.direction[k]=l.nativePrimaryPointPerCorner?0.f:float(l.vector[k]);
        v.base[k]=float(int(falloff[k])+
            ((mode==2 && src.hasColor)?int(std::int16_t(src.color[k])):0));
        for(unsigned row=0;row<3;++row) {
            const auto b=basis.column[k][row];
            if(b< -16777216 || b>16777216)return false;
            v.column[k][row]=float(b);
        }
        v.column[k][3]=float(l.additionalLight.color[2-k]);
    }
    v.delta[3]=float(std::int16_t(l.color[2]));
    v.normal[3]=float(std::int16_t(l.color[1]));
    v.direction[3]=float(std::int16_t(l.color[0]));
    return std::int64_t(v.target[2])==params[3] && std::int64_t(v.target[3])==params[4];
}


// Keep clip positions in a static second stream. One 32-byte record per
// original corner, repeated only when triangles are needed for coverage.
// Attribute S16 is unnormalized. The material seed can exceed int16.
struct Clip {float x,y;};
struct Corner {
    float delta[3],base[3];
    std::int16_t normal[3],pad;
};
struct LightBlock {
    // range, near, directional R/G, direction xyz/B, then basis + point RGB
    float words[20];
};
struct Span {
    LightBlock light;
    unsigned first,count;
};
static_assert(sizeof(Corner)==32 && offsetof(Corner,normal)==24 && offsetof(Corner,base)==12);
static_assert(sizeof(Clip)==8 && sizeof(LightBlock)==80);

inline Clip clip(unsigned slot,unsigned size,unsigned copy) {
    const auto p=offset(slot);
    const float x=float(p%width)+(size?0.5f*size:(copy==1?2.f:0.f));
    const float y=float(p/width)+(size?0.5f*size:(copy==2?2.f:0.f));
    return {2.f*x/width-1.f,1.f-2.f*y/height};
}

inline Vertex expand(const Corner& c,const LightBlock& b) {
    Vertex v{};
    const auto* a=b.words;
    v.target[2]=a[0];v.target[3]=a[1];
    v.delta[3]=a[2];v.normal[3]=a[3];
    for(unsigned k=0;k<3;++k){
        v.base[k]=c.base[k];v.delta[k]=c.delta[k];v.normal[k]=float(c.normal[k]);
        for(unsigned n=0;n<4;++n)v.column[k][n]=a[8+4*k+n];
    }
    for(unsigned n=0;n<4;++n)v.direction[n]=a[4+n];
    return v;
}

inline void splitControl(const Vertex& v,Corner& c,LightBlock& b) {
    auto* a=b.words;
    a[0]=v.target[2];a[1]=v.target[3];a[2]=v.delta[3];a[3]=v.normal[3];
    for(unsigned n=0;n<4;++n)a[4+n]=v.direction[n];
    c.pad=0;
    for(unsigned k=0;k<3;++k) {
        c.base[k]=v.base[k];c.normal[k]=std::int16_t(v.normal[k]);c.delta[k]=v.delta[k];
        for(unsigned n=0;n<4;++n)a[8+4*k+n]=v.column[k][n];
    }
}

template<class State>
inline bool prepareBlock(LightBlock& b,const State& l,const PreparedPointCornerBasis& basis) {
    auto* a=b.words;
    for(unsigned n=0;n<2;++n){
        const auto p=l.additionalPointParams[3+n];
        if(p<0 || std::int64_t(float(p))!=p)return false;
        a[n]=float(p);
    }
    a[2]=float(std::int16_t(l.color[2]));
    a[3]=float(std::int16_t(l.color[1]));
    a[7]=float(std::int16_t(l.color[0]));
    for(unsigned k=0;k<3;++k) {
        const auto direction=l.nativePrimaryPointPerCorner?0:l.vector[k];
        if(std::int64_t(float(direction))!=direction)return false;
        a[4+k]=float(direction);
        for(unsigned row=0;row<3;++row) {
            const auto x=basis.column[k][row];
            if(x< -16777216 || x>16777216)return false;
            a[8+4*k+row]=float(x);
        }
        a[11+4*k]=float(l.additionalLight.color[2-k]);
    }
    return true;
}

template<class Authored>
inline void prepareMaterial(Corner& c,const Authored& src,unsigned mode,const std::int16_t* falloff) {
    c.pad=0;
    for(unsigned k=0;k<3;++k){
        c.normal[k]=src.normal[k];
        c.base[k]=float(int(falloff[k])+((mode==2 && src.hasColor)?int(std::int16_t(src.color[k])):0));
    }
}

template<class State,class Authored>
inline bool prepareCorner(Corner& c,const State& l,const Authored& src,unsigned mode,
    const std::int16_t* falloff,const float xyz[3]) {
    for(unsigned k=0;k<3;++k)if(!std::isfinite(xyz[k]))return false;
    std::int32_t pos[3];
    native_corner_view_position(xyz,l.additionalPointView,pos);
    for(unsigned k=0;k<3;++k){
        const auto d=std::int64_t(l.additionalPointParams[k])-pos[k];
        if(d< -16777216 || d>16777216)return false;
        c.delta[k]=float(d);
    }
    prepareMaterial(c,src,mode,falloff);
    return true;
}

struct Comparison {
    unsigned missing=0,channels=0,corners=0,peak=0;
    bool exact()const{return !missing && !channels;}
};
template<class Quad>
inline Comparison compareQuad(const volatile std::uint32_t* pixels,unsigned first,
    const Quad& cpu,Quad& gpu) {
    Comparison result{};
    for(unsigned c=0;c<4;++c){
        const auto pixel=pixels[offset(first+c)];
        if(!covered(pixel)){++result.missing;continue;}
        bool mismatch=false;
        for(unsigned k=0;k<3;++k){
            const auto q=unpack(pixel,k);
            gpu.corner[c][k]=shade(q);
            if(gpu.corner[c][k]==cpu.corner[c][k])continue;
            const auto diff=unsigned(std::abs(q-code(cpu.corner[c][k])));
            if(diff>result.peak)result.peak=diff;
            ++result.channels;
            mismatch=true;
        }
        result.corners+=unsigned(mismatch);
    }
    return result;
}

// Known output codes exercise axes, signed input, near/far selection,
// outside/zero distance, back-facing rejection and channel saturation.
inline Vertex control(unsigned i) {
    Vertex v{};
    v.base[0]=256.f;v.base[1]=512.f;v.base[2]=768.f;
    v.normal[0]=4096.f;
    v.target[2]=65536.f;v.target[3]=0.f;
    v.delta[0]=65536.f;
    for(unsigned k=0;k<3;++k) {
        v.column[k][k]=65536.f;
        v.column[k][3]=float((k+1)*256);
    }
    if(i>=synthetic){
        const auto& x=captures[i-synthetic];
        v.target[2]=float(x.range);v.target[3]=float(x.nearLimit);
        for(unsigned k=0;k<3;++k){
            v.delta[k]=float(x.delta[k]);v.normal[k]=float(x.normal[k]);
            v.base[k]=float(x.base[k]);v.column[k][3]=float(x.point[k]);
            for(unsigned j=0;j<3;++j)v.column[k][j]=float(x.basis[3*k+j]);
        }
        return v;
    }
    switch(i) {
        case 0:v.delta[0]=0.f;break;
        case 1:v.direction[0]=32.f;v.delta[3]=128.f;v.normal[3]=256.f;v.direction[3]=384.f;break;
        case 2:v.target[2]=1048576.f;break;
        case 3:v.target[3]=65537.f;break;
        case 4:v.delta[0]=65537.f;v.target[3]=99999.f;break;
        case 5:v.delta[0]=-65536.f;v.target[2]=1048576.f;break;
        case 6:v.delta[0]=-65536.f;v.target[2]=1048576.f;v.column[0][0]=-65536.f;break;
        case 7:v.base[0]=-256.f;v.base[1]=7935.f;v.base[2]=9000.f;break;
        case 8:case 9: // 224 and 899, immediately below the failing squares
            v.delta[0]=i==8?3839.f:7679.f;v.target[3]=1024.f;
            for(auto& col:v.column)col[3]=16.f;
            break;
    }
    return v;
}
constexpr int syntheticCodes[synthetic][3]={
    {1,2,3},{2,4,6},{2,4,6},{31,31,31},{1,2,3},{1,2,3},{2,4,6},{0,30,31},
    {18,19,20},{17,18,19}
};
inline const int* expected(unsigned i){
    return i<synthetic?syntheticCodes[i]:captures[i-synthetic].cpu;
}

// Stage in cached memory. The GPU stream is uncached and must never
// be the source of a read/modify/write loop during input preparation.
struct Batch {
    std::vector<Corner> records;
    std::vector<Span> spans;
    unsigned copies=1;
    unsigned lastSlot=0,merged=0;
    bool haveSlot=false;

    unsigned count()const{return unsigned(records.size())/copies;}
    unsigned bytes()const{return unsigned(records.size()*sizeof(Corner));}
    unsigned uniformBytes()const{return unsigned(spans.size()*sizeof(LightBlock));}
    void append(const Corner& corner){
        for(unsigned k=0;k<copies;++k)records.push_back(corner);
        ++spans.back().count;
    }
    void reset(bool triangle){
        copies=triangle?3:1;
        records.clear();spans.clear();haveSlot=false;merged=0;
        records.reserve(capacity*copies);
        spans.reserve(controls+capacity/4);
        for(unsigned n=0;n<controls;++n){
            LightBlock b;
            Corner c;
            splitControl(control(n),c,b);
            spans.push_back({b,n,0});
            append(c);
        }
    }
    bool same(unsigned slot)const{return haveSlot && lastSlot==slot;}
    void quad(unsigned slot,const LightBlock& b,const Corner (&c)[4],bool combine=false){
        if(!same(slot)){
            // Position identity stays slot-specific. Only the five shader
            // uniforms may cross a slot boundary, after a full comparison.
            if(combine && haveSlot && !std::memcmp(&spans.back().light,&b,sizeof(b)))++merged;
            else spans.push_back({b,count(),0});
            lastSlot=slot;haveSlot=true;
        }
        for(const auto& v:c)append(v);
    }
    // Fill every remaining cell with its address encoded in RGB555.
    // A control-only draw in the first row cannot detect vertical offsets
    // or a stream wrap at the bottom of the surface.
    void fillGrid(){
        static_assert(controls%4==0 && capacity%4==0 && capacity*3<64000);
        LightBlock block{};
        for(unsigned n=controls;n<capacity;n+=4){
            Corner c[4]{};
            for(unsigned k=0;k<4;++k)for(unsigned j=0;j<3;++j)
                c[k].base[j]=float(((n+k)>>(5*j))&31)*256.f;
            quad(0,block,c);
        }
    }
    Vertex inspect(unsigned index)const{
        for(const auto& s:spans)if(index>=s.first && index-s.first<s.count)
            return expand(records[index*copies],s.light);
        return {};
    }
};
} // namespace lagi::gpu_light
