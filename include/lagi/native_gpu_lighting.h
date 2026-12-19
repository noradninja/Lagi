#pragma once
#include "lagi/native_point_corner_exact.h"
#include "lagi/native_gpu_lighting_cases.h"
#include <cstddef>
#include <cmath>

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
} // namespace lagi::gpu_light
