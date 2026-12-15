#pragma once
#include <cmath>

namespace lagi {
// Both audited native town RBG ground tasks publish a zero-height plane.
// Only the existing recognized ground-effect materials may enter this
// experiment, and only if their transform is nearly horizontal and close
// to that plane. Do not snap arbitrary native geometry to the ground.
constexpr float nativeGroundEffectBaseline=-0.03f;
constexpr float nativeGroundEffectBasisTolerance=2.0f/65536.0f;
constexpr float nativeGroundEffectHeightTolerance=0.02f;
constexpr int nativeGroundEffectBiasUnits=8;
struct NativeGroundEffectPolicy {
    float correction=0.0f;
    bool depthBias=false;
};
inline NativeGroundEffectPolicy nativeGroundEffectPolicy(bool recognized,
    bool candidate,bool centeredNativeView,float yBasisX,float yBasisZ,float originY) {
    if(!recognized)return {};
    if(candidate && centeredNativeView && std::abs(yBasisX)<=nativeGroundEffectBasisTolerance &&
        std::abs(yBasisZ)<=nativeGroundEffectBasisTolerance &&
        std::abs(originY)<=nativeGroundEffectHeightTolerance)
        return {-originY,true};
    return {nativeGroundEffectBaseline,false};
}
} // namespace lagi
