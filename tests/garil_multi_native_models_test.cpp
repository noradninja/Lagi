#include <array>
#include <vector>
#include <cassert>
#include <cstdint>
struct FP{int v{};int asS32()const{return v;}};
struct sVec3_FP{FP a[3]{};FP operator[](unsigned i)const{return a[i];}};
struct s_workAreaCopy{};
struct sBattleTargetable{std::uint32_t m50_flags{};std::int16_t m58{};std::int8_t m5E_impactForce{},m60{};sVec3_FP m10_position{};};
struct Bone{unsigned m4_count;};
struct s_3dModel{
    unsigned m52_targetableCount{},m50_targetBoneCount{};sBattleTargetable* m54_targetables{};
    sVec3_FP* m58_targetablePositions{};std::vector<Bone>* m40{};std::vector<std::vector<sVec3_FP>> m44_hotpointData;
};
struct sEnemyLifeMeterTask{std::uint8_t m31{};};
struct Engine{struct{bool m1000{};}m188_flags;}engine;
struct Overlay{Engine* m4_battleEngine=&engine;}overlay;
struct Manager{int m2_currentBattleOverlayId{};Overlay* m10_battleOverlay=&overlay;}manager;
auto* gBattleManager=&manager;
struct File{unsigned getSaturnPtr(unsigned p){return p;}}file;auto* g_BTL_A5=&file;
struct Resource{}testResource;struct Entry{Resource* mC_fileBundle=&testResource;};std::array<Entry,1> dramAllocatorEnd;
unsigned ea{},hitCount{},effect{},retire{},displayCount{};int hitKind{},number{};sVec3_FP* effectPosition{};
unsigned readSaturnEA(unsigned p){ea=p;return p+1;}
const unsigned* lagiNativeBattleParticleQuad(unsigned p){static unsigned quad;quad=p;return &quad;}
void createParticleEffect(Resource* r,const unsigned* q,const sVec3_FP* p,void* v,void* a,int scale,void* c,int life){assert(r==&testResource&&*q==ea+1&&p==effectPosition&&!v&&!a&&scale==0x30000&&!c&&!life);++effect;}
sVec3_FP* getBattleTargetablePosition(sBattleTargetable& t){return &t.m10_position;}
void createHitSparkEffect(s_workAreaCopy*,sBattleTargetable& t,int mode){assert(mode==0);hitKind=t.m5E_impactForce;++hitCount;}
void createDamageDisplayTask(s_workAreaCopy*,std::int16_t n,sVec3_FP*,int mode){assert(mode==1);number=n;++displayCount;}
void deleteTargetable(sBattleTargetable*){++retire;}
#include "../src/integration/lagi_garil_multi_native_models.inc"
int main(){
    sBattleTargetable targets[2]{};sVec3_FP stable[2]{};std::vector<Bone> bones{{2}};
    std::vector<s_3dModel> models(3);
    auto& m=models[0];m.m52_targetableCount=2;m.m50_targetBoneCount=1;m.m54_targetables=targets;m.m58_targetablePositions=stable;m.m40=&bones;m.m44_hotpointData={{{{{1},{2},{3}}},{{{4},{5},{6}}}}};
    assert(lagiGarilMultiRefreshTargets(models)&&stable[1][2].asS32()==6);
    m.m44_hotpointData[0].pop_back();stable[0].a[0].v=99;
    assert(!lagiGarilMultiRefreshTargets(models)&&stable[0][0].asS32()==99);
    m.m44_hotpointData[0].push_back({{{4},{5},{6}}});assert(lagiGarilMultiRefreshTargets(models));
    lagiGarilMultiSetDamageWeight(models,2,20);assert(targets[0].m60==20&&targets[1].m60==20);
    s_workAreaCopy owner;lagi::GarilMultiDamageState damage{100,0,false};std::uint32_t flags=0;sEnemyLifeMeterTask meter;sVec3_FP world;
    std::array<LagiGarilMultiModelImpact,3> impacts{};
    targets[0].m50_flags=0x80000;targets[0].m58=15;targets[0].m5E_impactForce=3;effectPosition=&targets[0].m10_position;
    assert(lagiGarilMultiApplyDamage(&owner,models,damage,flags,meter,world,impacts));
    assert(damage.health==85&&hitCount==1&&effect==1&&hitKind==2&&targets[0].m5E_impactForce==3&&ea==0x060B40FC&&impacts[0].marker==0);
    manager.m2_currentBattleOverlayId=1;targets[1].m50_flags=0x80000;targets[1].m58=20;targets[1].m5E_impactForce=1;effectPosition=&targets[1].m10_position;
    engine.m188_flags.m1000=true;assert(lagiGarilMultiApplyDamage(&owner,models,damage,flags,meter,world,impacts));
    assert(damage.health==65&&displayCount==1&&number==35&&ea==0x060B4100&&impacts[0].marker==10);
    assert((impacts[0].position==std::array<std::int32_t,3>{4,5,6}));
    bool retired=false;lagiGarilMultiRetireTargets(models,retired);lagiGarilMultiRetireTargets(models,retired);assert(retired&&retire==2&&flags==0&&m.m52_targetableCount==2);
}
