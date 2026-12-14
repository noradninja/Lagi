#pragma once
#include <cmath>
#include <cstdint>

namespace lagi {
// CPU reference for the existing 352x224 native viewport. This is diagnostic
// only: it never changes a vertex, projection matrix or GPU depth state.
struct GroundReferenceProjection {
    float x=0, y=0, viewZ=0;
    bool visible=false;
};
inline GroundReferenceProjection projectGroundReference(const float view[12],
    float x,float y,float z,float scaleX,float scaleY) {
    const float vx=view[0]*x+view[1]*y+view[2]*z+view[3];
    const float vy=view[4]*x+view[5]*y+view[6]*z+view[7];
    const float vz=view[8]*x+view[9]*y+view[10]*z+view[11];
    if(!std::isfinite(vz)||vz<=0.00001f)return {};
    const float sx=176.0f+176.0f*scaleX*vx/vz;
    const float sy=112.0f-112.0f*scaleY*vy/vz;
    return {sx,sy,vz,std::isfinite(sx)&&std::isfinite(sy)&&
        sx>=0.f&&sx<352.f&&sy>=0.f&&sy<224.f};
}
struct GroundReferenceDot {int x=0,y=0;bool valid=false;};
// RBG resolve samples at the native target's texel centers, then applies
// the same inverse wide-X transform as the current shader.
inline GroundReferenceDot groundReferenceDot(GroundReferenceProjection p,
    float inverseXScale) {
    if(!p.visible||!std::isfinite(inverseXScale)||inverseXScale<=0.f)return {};
    const float x=std::floor(176.f+(std::floor(p.x)+0.5f-176.f)*inverseXScale);
    if(!std::isfinite(x)||x<-32768.f||x>32767.f)return {};
    return {int(x),int(std::floor(p.y)),true};
}
struct GroundReferenceMap {float x=0,y=0;};
inline GroundReferenceMap groundReferenceMap(const float transform[8],
    GroundReferenceDot dot,float k) {
    const float x=float(dot.x),y=float(dot.y);
    return {k*(transform[0]+transform[4]*y+transform[2]*x)+transform[6],
            k*(transform[1]+transform[5]*y+transform[3]*x)+transform[7]};
}
} // namespace lagi
