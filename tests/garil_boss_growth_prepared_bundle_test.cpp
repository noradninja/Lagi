// Real supplied Azel decoder bodies, with rendering-only types omitted.
#include <array>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>
#include "lagi/garil_boss_growth_prepared_bundle.h"
using u8=std::uint8_t;using u16=std::uint16_t;using u32=std::uint32_t;using s16=std::int16_t;using s32=std::int32_t;
using sVec3_FP=std::array<s32,3>;using sVec3_S16_12_4=std::array<s16,3>;using sVec3_U16=std::array<u16,3>;
static u16 READ_BE_U16(const u8* p){return u16(unsigned(p[0])*256+p[1]);}
static u32 READ_BE_U32(const u8* p){return (u32(READ_BE_U16(p))<<16)|READ_BE_U16(p+2);}
static s16 READ_BE_S16(const u8* p){return static_cast<s16>(READ_BE_U16(p));}
static s32 READ_BE_S32(const u8* p){return static_cast<s32>(READ_BE_U32(p));}
struct sProcessed3dModel{
    struct sQuadExtra{sVec3_S16_12_4 m0_normals;sVec3_U16 m6_colors;};
    struct sQuad{std::array<u16,4> m0_indices;u16 m8_lightingControl,mA_CMDCTRL,mC_CMDPMOD,mE_CMDCOLR,m10_CMDSRCA,m12_onCollisionScriptIndex;std::vector<sQuadExtra> m14_extraData;};
    sProcessed3dModel(u8*,u32);
    u8* _base{};s32 m0_radius{};u32 m4_numVertices{};std::vector<sVec3_S16_12_4> m8_vertices;std::vector<sQuad> mC_Quads;
    void patchFilePointers(u32 offset){for(auto& q:mC_Quads){q.mE_CMDCOLR+=offset;q.m10_CMDSRCA+=offset;}}
};
#include "animation_declarations.inc"
#include "bundle_declarations.inc"
#include "model_decoder.inc"
#include "animation_decoder.inc"
#include "bundle_decoder.inc"
using namespace lagi;
static unsigned retired{};
struct Retire{void operator()(sProcessed3dModel* model)const{assert(model);++retired;}};
using Prepared=BossGrowthPreparedBundle<s_fileBundle,sModelHierarchy,sStaticPoseData,sAnimationData,Retire>;
using Bytes=std::vector<u8>;
static Bytes read(const std::string& name){std::ifstream f(name,std::ios::binary);return Bytes(std::istreambuf_iterator<char>(f),{});}
static unsigned checkTree(sModelHierarchy* n){
    unsigned quads=0;
    for(;n;n=n->m8_nextNode){
        if(n->m0_3dModel)for(auto& q:n->m0_3dModel->mC_Quads){assert(q.m10_CMDSRCA>=0x2400&&q.mE_CMDCOLR>=0x2400);++quads;}
        if(n->m4_subNode)quads+=checkTree(n->m4_subNode);
    }
    return quads;
}
int main(int argc,char** argv){
    assert(argc==2);const std::string dir=std::string(argv[1])+"/";auto common=read(dir+"COMMON.DAT");
    for(unsigned level=1;level<=5;++level){
        const unsigned row=0x65e8+92*level+8;
        const BossGrowthReplacementKeys keys{READ_BE_U16(common.data()+row),READ_BE_U16(common.data()+row+2),READ_BE_U16(common.data()+row+4),unsigned(READ_BE_U16(common.data()+row+4))+8,18};
        auto mcb=read(dir+"DRAGON"+std::to_string(level)+".MCB"),cgb=read(dir+"DRAGON"+std::to_string(level)+".CGB");
        Prepared prepared;
        for(unsigned repeat=0;repeat<3;++repeat){
            auto oldRetired=retired;assert(prepared.prepare(mcb,cgb,keys));auto* bundle=prepared.get();assert(bundle);
            assert(bundle->getRawBuffer()!=mcb.data());assert(!prepared.prepare(mcb,cgb,keys));
            auto* body=bundle->getModelHierarchy(keys.body);auto* shadow=bundle->getModelHierarchy(keys.shadow);
            assert(body!=shadow&&body->countNumberOfBones()==prepared.info().bones&&shadow->countNumberOfBones()==prepared.info().bones);
            assert(checkTree(body)+checkTree(shadow)==prepared.info().quads);
            assert(bundle->getStaticPose(keys.pose,prepared.info().bones)->m0_bones.size()==prepared.info().bones);
            for(unsigned i=0;i<18;++i){auto* a=bundle->getAnimation(keys.firstAnimation+4*i);assert(a->m2_numBones==prepared.info().bones&&a->m8_trackHeader.size()==prepared.info().bones);}
            const unsigned expected=2*prepared.info().bones;prepared.reset();assert(!prepared.get()&&retired-oldRetired==expected);
            prepared.reset();assert(retired-oldRetired==expected);
        }
        cgb.pop_back();assert(!prepared.prepare(mcb,cgb,keys)&&!prepared.get());
    }
}
