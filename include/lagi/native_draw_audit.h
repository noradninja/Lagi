#pragma once
#include <algorithm>
#include <cmath>

namespace lagi {
// Conservative screen bounds, not a coverage mask. Reject near-plane
// crossings rather than extrapolating an invalid projected corner.
struct NativeAuditBounds {
    float left=0,top=0,right=0,bottom=0;
    float minDepth=0,maxDepth=0,minY=0,maxY=0;
    bool valid=false;
};
inline NativeAuditBounds nativeAuditProject(const float (&xyz)[4][3],
    const float* wvp,unsigned width,unsigned height) {
    NativeAuditBounds b{};
    if(!width||!height)return b;
    for(unsigned i=0;i<4;++i) {
        const auto& v=xyz[i];
        float clip[4]{};
        for(unsigned k=0;k<4;++k)
            clip[k]=v[0]*wvp[k]+v[1]*wvp[4+k]+v[2]*wvp[8+k]+wvp[12+k];
        if(!std::isfinite(clip[3])||clip[3]<=0.00001f)return {};
        const float x=(clip[0]/clip[3]*0.5f+0.5f)*width;
        const float y=(0.5f-clip[1]/clip[3]*0.5f)*height;
        const float z=clip[2]/clip[3];
        if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)||!std::isfinite(v[1]))return {};
        if(!i)b={x,y,x,y,z,z,v[1],v[1],true};
        else {
            b.left=std::min(b.left,x);b.top=std::min(b.top,y);
            b.right=std::max(b.right,x);b.bottom=std::max(b.bottom,y);
            b.minDepth=std::min(b.minDepth,z);b.maxDepth=std::max(b.maxDepth,z);
            b.minY=std::min(b.minY,v[1]);b.maxY=std::max(b.maxY,v[1]);
        }
    }
    b.left=std::max(0.f,b.left);b.top=std::max(0.f,b.top);
    b.right=std::min(float(width),b.right);b.bottom=std::min(float(height),b.bottom);
    b.valid=b.left<b.right&&b.top<b.bottom;
    return b;
}
inline NativeAuditBounds nativeAuditOverlap(const NativeAuditBounds& a,const NativeAuditBounds& b) {
    if(!a.valid||!b.valid)return {};
    NativeAuditBounds r{};
    r.left=std::max(a.left,b.left);r.top=std::max(a.top,b.top);
    r.right=std::min(a.right,b.right);r.bottom=std::min(a.bottom,b.bottom);
    r.valid=r.left<r.right&&r.top<r.bottom;
    return r;
}
} // namespace lagi
