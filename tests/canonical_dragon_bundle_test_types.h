#pragma once
#include <cassert>
#include <cstdint>
using u8=std::uint8_t;using u32=std::uint32_t;
inline u32 READ_BE_U32(const u8* p){return (u32(p[0])<<24)|(u32(p[1])<<16)|(u32(p[2])<<8)|p[3];}
inline unsigned models{},poses{},animations{},nodes{},retired{};
struct sProcessed3dModel {
    bool retiredFlag{};unsigned patch{};
    sProcessed3dModel(u8*,u32){++models;}
    ~sProcessed3dModel(){assert(retiredFlag);--models;}
    void patchFilePointers(u32 v){patch=v;}
};
struct sStaticPoseData {sStaticPoseData(u8*,u32,u32){++poses;}~sStaticPoseData(){--poses;}};
struct sAnimationData {sAnimationData(u8*,u32){++animations;}~sAnimationData(){--animations;}};
struct sModelHierarchy {
    sProcessed3dModel* m0_3dModel{};sModelHierarchy* m4_subNode{},*m8_nextNode{};
    sModelHierarchy(){++nodes;}~sModelHierarchy(){--nodes;}
};
namespace lagi::azel_bridge {
inline void retire_native_model(sProcessed3dModel* p){assert(p&&!p->retiredFlag);p->retiredFlag=true;++retired;}
}
