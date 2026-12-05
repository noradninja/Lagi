#pragma once
#include "lagi/canonical_dragon_bundle.h"
#include "lagi/lagi_render_bridge.h"
struct s_fileBundle;
struct sProcessed3dModel;
struct sModelHierarchy;
struct sStaticPoseData;
struct sAnimationData;
namespace lagi {
struct CanonicalDragonRetireMesh {
    void operator()(sProcessed3dModel* model)const{azel_bridge::retire_native_model(model);}
};
using NativeCanonicalDragonBundle=CanonicalDragonBundle<s_fileBundle,sProcessed3dModel,
    sModelHierarchy,sStaticPoseData,sAnimationData,CanonicalDragonRetireMesh>;
}
