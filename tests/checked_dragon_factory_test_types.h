#pragma once
#include <array>
#include <cassert>
#include <cstdint>
#include <vector>
using u8=std::uint8_t;using u16=std::uint16_t;using u32=std::uint32_t;using s32=std::int32_t;
inline u16 READ_BE_U16(const u8* p){return u16(unsigned(p[0])*256+p[1]);}
inline u32 READ_BE_U32(const u8* p){return (u32(READ_BE_U16(p))<<16)|READ_BE_U16(p+2);}
inline unsigned models{},poses{},animations{},nodes{},retired{};
struct sProcessed3dModel {
    bool retiredFlag{};
    sProcessed3dModel(u8*,u32){++models;}
    ~sProcessed3dModel(){assert(retiredFlag);--models;}
    void patchFilePointers(u32){}
};
struct sStaticPoseData {std::vector<int> m0_bones;sStaticPoseData(u8*,u32,u32 n):m0_bones(n){++poses;}~sStaticPoseData(){--poses;}};
struct sAnimationData {u16 m2_numBones;sAnimationData(u8* b,u32 o):m2_numBones(READ_BE_U16(b+o+2)){++animations;}~sAnimationData(){--animations;}};
struct sModelHierarchy {
    sProcessed3dModel* m0_3dModel{};sModelHierarchy* m4_subNode{},*m8_nextNode{};
    sModelHierarchy(){++nodes;}~sModelHierarchy(){--nodes;}
    unsigned countNumberOfBones(){return 1+(m4_subNode?m4_subNode->countNumberOfBones():0)+(m8_nextNode?m8_nextNode->countNumberOfBones():0);}
};
namespace lagi::azel_bridge {
inline void retire_native_model(sProcessed3dModel* p){assert(p&&!p->retiredFlag);p->retiredFlag=true;++retired;}
}
