#include "lagi/garil_boss_growth_pose.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <string>
using namespace lagi;
using Vec=BossGrowthTranslation;
struct Bone {Vec m0_translation{},rotation{1,2,3},scale{4,5,6};};
struct Pose {std::vector<Bone> m0_bones;};
struct Point {std::uint32_t flags{},radius{};Vec m4{};};
struct Hotpoint {std::vector<Point> m0;unsigned m4_count{};};
using Hotpoints=std::vector<Hotpoint>;
struct Model {unsigned m12_numBones{};std::vector<Bone> m2C_poseData;Hotpoints* m40{};};
struct Bytes {
    std::vector<std::uint8_t> b;
    unsigned w(unsigned i)const{return unsigned(b.at(i))*256+b.at(i+1);}
    std::uint32_t l(unsigned i)const{return w(i)*65536u+w(i+2);}
    Vec vec(unsigned i)const{return {static_cast<std::int32_t>(l(i)),static_cast<std::int32_t>(l(i+4)),static_cast<std::int32_t>(l(i+8))};}
};
Bytes load(const std::string& path){std::ifstream f(path,std::ios::binary);return {{std::istreambuf_iterator<char>(f),{}}};}
static Hotpoints points(const Bytes& c,unsigned ea,unsigned n) {
    Hotpoints result(n);
    for(unsigned i=0;i<n;++i){auto& group=result[i];const auto a=c.l(ea-0x200000+i*8)-0x200000;group.m4_count=c.l(ea-0x200000+i*8+4);
        for(unsigned j=0;j<group.m4_count;++j){const auto p=a+j*20;group.m0.push_back({c.l(p),c.l(p+16),c.vec(p+4)});}}
    return result;
}
int main(int argc,char** argv){
    assert(argc==4);const auto common=load(argv[1]),main=load(argv[2]);const std::string dir=argv[3];
    auto w=[&](unsigned a){return main.w(a-0x06006000);};
    assert(w(0x0600b7de)==0x7424 && w(0x0600b7dc)==0x8ff5 && w(0x06015050)==0x4b10);
    assert(w(0x0601505a)==0x7c24 && w(0x0601505e)==0x7d24 && w(0x0600b928)==0x7404 && w(0x0600b92a)==0x7e14);
    const unsigned boneCounts[]={31,32,32,31,33},pointCounts[]={0,6,6,9,8};
    for(unsigned level=0;level<5;++level){
        const auto a=load(dir+"/DRAGON"+std::to_string(level)+".MCB"),b=load(dir+"/DRAGONC"+std::to_string(level)+".MCB");
        const auto row=0x65e8+0x5c*level,n=boneCounts[level],pa=a.l(common.w(row+12)),pb=b.l(common.w(row+0x54));
        auto source=points(common,common.l(row+0x10),n),change=points(common,common.l(row+0x58),n);
        Model model;model.m12_numBones=n;model.m40=&source;Pose pose;
        for(unsigned i=0;i<n;++i){model.m2C_poseData.push_back({a.vec(pa+i*36)});pose.m0_bones.push_back({b.vec(pb+i*36)});}
        model.m2C_poseData[1].m0_translation[0]+=123; // use the live pose, not the static base
        const auto initial=model.m2C_poseData;const auto originalPoints=source;
        BossGrowthPoseSnapshot snapshot;Hotpoints privatePoints;
        const auto pointBones=common.w(row+6);
        assert(prepareBossGrowthPose(model,pose,&change,pointBones,snapshot,privatePoints));
        unsigned total=0;for(const auto& group:snapshot.currentPoints)total+=group.size();assert(total==pointCounts[level]);
        assert(!applyBossGrowthPose(model,privatePoints,snapshot,0)); // private table not yet bound
        model.m40=&privatePoints;
        for(int weight:{0x10000,0x8001,0,0x10000}){
            assert(applyBossGrowthPose(model,privatePoints,snapshot,weight));
            assert(model.m2C_poseData[0].m0_translation==initial[0].m0_translation);
            for(unsigned i=1;i<n;++i){
                for(unsigned axis=0;axis<3;++axis) {
                    assert(model.m2C_poseData[i].m0_translation[axis]==bossMorphPair32(initial[i].m0_translation[axis],pose.m0_bones[i].m0_translation[axis],weight));
                }
                assert(model.m2C_poseData[i].rotation==initial[i].rotation && model.m2C_poseData[i].scale==initial[i].scale);}
            for(unsigned i=0;i<n;++i)for(unsigned j=0;j<source[i].m4_count;++j){
                const auto& q=privatePoints[i].m0[j];const auto& original=originalPoints[i].m0[j];
                assert(q.flags==original.flags && q.radius==original.radius && source[i].m0[j].m4==original.m4);
                for(unsigned axis=0;axis<3;++axis)assert(q.m4[axis]==(i<pointBones?bossMorphPair32(original.m4[axis],change[i].m0[j].m4[axis],weight):original.m4[axis]));}
        }
        const auto saved=model.m2C_poseData[1].m0_translation;
        privatePoints.pop_back();assert(!applyBossGrowthPose(model,privatePoints,snapshot,0));assert(model.m2C_poseData[1].m0_translation==saved);
    }
}
