#include "lagi/garil_gigralyph_damage_runtime.h"
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>
using u8=std::uint8_t;using u32=std::uint32_t;using s16=std::int16_t;using s32=std::int32_t;
using sVec3_FP=lagi::GigralyphVec;
static std::vector<unsigned char> prg,common;
static std::vector<std::string> events;
struct File {u32 getSaturnPtr(u32 ea){return ea;}} file;
static File* g_BTL_A5_2=&file;
static u32 readSaturnU16(u32 ea){const auto i=ea-0x06054000;return unsigned(prg.at(i))*256+prg.at(i+1);}
static u32 readSaturnU32(u32 ea){return readSaturnU16(ea)*65536u+readSaturnU16(ea+2);}
static u32 readSaturnEA(u32 ea){return readSaturnU32(ea);}
struct sAnimationData{unsigned key{},m2_numBones=1;};
struct Bundle {std::vector<std::unique_ptr<sAnimationData>> animations;
 sAnimationData* getAnimation(unsigned key){animations.emplace_back(new sAnimationData{key,1});return animations.back().get();}
} bundle;
struct s_3dModel{unsigned m12_numBones=1;};
static void setupModelAnimation(s_3dModel*,sAnimationData* a){events.push_back("animation:"+std::to_string(a?a->key:0));}
static void stepAnimation(s_3dModel*){events.push_back("step");}
struct Allocation{} allocation;
struct Resource{Bundle* m0_fileBundle=&bundle;Allocation* m4_vd1Allocation=&allocation;} mockResource;
struct Slot{Resource* mC_fileBundle=&mockResource;};static std::vector<Slot> dramAllocatorEnd(1);
static const std::vector<int>* lagiNativeBattleParticleQuad(u32 ea){assert(ea==0x060b6c88);static std::vector<int> q{1};return &q;}
static void createParticleEffect(Resource*,const std::vector<int>*,sVec3_FP*,void*,void*,int scale,void*,int lifetime){assert(scale==0x8000&&!lifetime);events.push_back("particle");}
struct Target{u32 m50_flags{};s16 m58{};u8 m5E_impactForce{};sVec3_FP m1C{},m28{},m34_impactVector{};};
struct sEnemyLifeMeterTask{std::vector<std::unique_ptr<s16>> heap;s16* m24{};sVec3_FP m10{};sVec3_FP* m0{};u8 m31{};};
static bool failAllocation=false;
static void* allocateHeapForTask(sEnemyLifeMeterTask* m,unsigned n){assert(n==sizeof(s16));if(failAllocation)return nullptr;m->heap.emplace_back(new s16{});return m->heap.back().get();}
struct s_battleEngine {struct{bool m1000{};}m188_flags;unsigned m22C_dragonCurrentQuadrant{};std::array<s32,4> m364_perQuadrantDragonAltitude{1,2,3,4},m374_perQuadrantEnemyAltitude{};};
static void battleEngine_displayAttackName(int index,int duration,int p){assert(duration==30&&!p);events.push_back("text:"+std::to_string(index));}
static void playSystemSoundEffect(int sound){events.push_back("sound:"+std::to_string(sound));}
static void battleEngine_FlagQuadrantBitForSafety(int v){assert(!v);events.push_back("safe");}
static void battleEngine_FlagQuadrantBitForAttack(int v){assert(!v);events.push_back("attack");}
static void battleEngine_FlagQuadrantBitForDanger(int v){assert(v==15);events.push_back("danger");}
static sVec3_FP readGigralyphVector(const sVec3_FP& v){return v;}
static bool spawnGigralyphHitEffect(void*,const sVec3_FP&,const sVec3_FP&){events.push_back("model-effect");return true;}
static void createHitSparkEffect(void*,Target&,int v){assert(!v);events.push_back("hit");}
static void createDamageDisplayTask(void*,int sum,sVec3_FP*,int v){assert(sum>0&&v==1);events.push_back("display");}
struct Shared{s16 cumulativeDamage{},largeHP=1000;u8 signal{},fb=2,fc{};};
struct Group{std::vector<Target> records;unsigned registered{};};
struct Actor {
 Shared* shared{};u32 flags{};s16 pendingDamage{},reactionTimer{},reactionHold{};
 u8 modelForm=1,modelVariant=2;std::array<Group,4> groups;
 std::array<u32,4> groupFlags{};std::array<s16,4> formTimers{};
 sVec3_FP reactionPosition{},meterAnchor{},rotationVelocity{};
 sEnemyLifeMeterTask* meter{};sEnemyLifeMeterTask* auxiliaryMeter{};
 const char* failureStage{};
 bool largeFailure(const char* stage){failureStage=stage;return false;}
 Bundle* m0_fileBundle=&bundle;std::vector<s_3dModel> models=std::vector<s_3dModel>(5);
 void accountHit(s16 damage){lagi::GigralyphDamageState s{pendingDamage,shared->cumulativeDamage,shared->largeHP};lagi::accountGigralyphHit(s,damage);pendingDamage=s.pending;shared->cumulativeDamage=s.cumulative;shared->largeHP=s.hp;}
 lagi::GigralyphDamageDecision pendingDecision(bool gate){const auto ea=lagi::gigralyphThresholdEA(modelForm);s16 threshold=0;if(ea){auto i=ea-0x200000;threshold=lagi::gigralyphSignedWord(unsigned(common.at(i))*256+common.at(i+1));}return lagi::gigralyphPendingDamage({pendingDamage,shared->cumulativeDamage,shared->largeHP},flags,gate,modelForm,threshold);}
 #include "../src/integration/lagi_gigralyph_damage.inc"
};
int main(int argc,char** argv){
 assert(argc==3);auto load=[](const char* p){std::ifstream f(p,std::ios::binary);return std::vector<unsigned char>((std::istreambuf_iterator<char>(f)),{});};prg=load(argv[1]);common=load(argv[2]);
 Shared shared;Actor a;a.shared=&shared;s_battleEngine engine;
 sEnemyLifeMeterTask meter;meter.m24=&shared.largeHP;a.meter=&meter;
 a.groups[0].registered=1;a.groups[0].records.push_back({0xa0000,20,1,{1,2,3},{4,5,6},{0x10000,0,-0x10000}});
 assert(a.updateDamage(engine));
 assert((events==std::vector<std::string>{"sound:112","particle","model-effect","hit"}));
 assert(a.groups[0].records[0].m50_flags==0 && a.pendingDamage==20 && shared.cumulativeDamage==20 && shared.largeHP==980);
 assert(a.reactionTimer==5&&a.reactionHold==150&&a.reactionPosition==a.groups[0].records[0].m1C);
 assert((a.rotationVelocity==sVec3_FP{0x18000,0,-0x18000}) && meter.m31==2);
 // Native pending gate still runs while fresh hits are disabled.
 events.clear();a.flags=0x80000000;engine.m188_flags.m1000=true;
 assert(a.updateDamage(engine));assert((events==std::vector<std::string>{"display"}));
 assert(!shared.signal&&a.pendingDamage==0&&a.meter==&meter&&meter.m31==2);
 // Only the authored 1000 total damage retires form1's meter.
 a.pendingDamage=980;shared.cumulativeDamage=1000;shared.largeHP=0;events.clear();
 assert(a.updateDamage(engine)&&shared.signal==1&&a.pendingDamage==0&&a.meter==nullptr&&meter.m31==11);
 assert(*meter.m24==0);shared.largeHP=2500;assert(*meter.m24==0);
 // A repeat display after retirement must not resurrect reward ownership.
 meter.m31&=~1u;a.pendingDamage=7;events.clear();
 assert(a.updateDamage(engine)&&shared.signal==1&&a.pendingDamage==0);
 assert(meter.heap.size()==1&&meter.m31==10&&events==std::vector<std::string>{"display"});
 // Hardware regression: six 51-point hits must not retire either meter.
 Shared mobileShared;mobileShared.largeHP=2500;Actor mobile;mobile.shared=&mobileShared;mobile.modelForm=2;
 sEnemyLifeMeterTask primary,aux;primary.m24=aux.m24=&mobileShared.largeHP;
 mobile.meter=&primary;mobile.auxiliaryMeter=&aux;
 mobile.groups[0].registered=1;mobile.groups[0].records.push_back({0,51,1,{},{},{}});
 for(unsigned hit=0;hit<6;++hit){mobile.groups[0].records[0].m50_flags=0xa0000;assert(mobile.updateDamage(engine));}
 assert(mobileShared.largeHP==2194&&mobileShared.cumulativeDamage==306&&!mobileShared.signal);
 assert(mobile.meter==&primary&&mobile.auxiliaryMeter==&aux&&!mobile.mainDamageMeterRetired&&!mobile.auxDamageMeterRetired);
 assert(primary.heap.empty()&&aux.heap.empty()&&primary.m31==2&&!aux.m31);
 // Form2/3 share HP and cumulative damage until actual threshold.
 mobile.modelForm=3;mobile.groups[0].records[0].m50_flags=0xa0000;mobile.groups[0].records[0].m58=2193;
 assert(mobile.updateDamage(engine)&&mobileShared.largeHP==1&&!mobileShared.signal);
 mobile.groups[0].records[0].m50_flags=0xa0000;mobile.groups[0].records[0].m58=1;
 assert(mobile.updateDamage(engine)&&mobileShared.signal==3&&mobileShared.largeHP==0);
 assert(!mobile.meter&&!mobile.auxiliaryMeter&&primary.m31==11&&aux.m31==8);
 primary.m31&=~1u;
 mobile.groups[0].records[0].m50_flags=0xa0000;mobile.groups[0].records[0].m58=19;
 events.clear();assert(mobile.updateDamage(engine));
 assert(mobileShared.largeHP==0&&mobileShared.cumulativeDamage==2519&&mobileShared.signal==3);
 assert(!mobile.pendingDamage&&primary.heap.size()==1&&aux.heap.size()==1);
 assert(primary.m31==10&&aux.m31==8&&*primary.m24==0&&*aux.m24==0);
 assert(events.back()=="display"&&!mobile.failureStage);
 // A legitimately missing first meter is still an error. Do not broadly
 // turn null pointers into success or bypass allocation failures.
 Shared missingShared;Actor missing;missing.shared=&missingShared;
 missing.groups[0].registered=1;missing.groups[0].records.push_back({0xa0000,1,1,{},{},{}});
 assert(!missing.updateDamage(engine)&&std::string(missing.failureStage)=="damage.refresh-meter");
 Shared failingShared;Actor failing;failing.shared=&failingShared;failing.pendingDamage=1;failingShared.cumulativeDamage=1000;
 sEnemyLifeMeterTask failingMeter;failingMeter.m24=&failingShared.largeHP;failing.meter=&failingMeter;
 failAllocation=true;assert(!failing.updateDamage(engine));failAllocation=false;
 assert(failing.meter==&failingMeter&&!failing.mainDamageMeterRetired&&!failingShared.signal);
 assert(std::string(failing.failureStage)=="damage.retire-main");
 // Form2 reset order is reverse groups then core, stepping every reset.
 events.clear();a.modelForm=2;assert(a.reactToFormHit(0,engine));
 const unsigned keys[]={0x7ac,0x7a8,0x7a4,0x7a0,0x79c};
 for(unsigned i=0;i<5;++i){assert(events[i*2]=="animation:"+std::to_string(keys[i]));assert(events[i*2+1]=="step");}
 // Form3 sideways hit reaction is quadrant/group-specific and preserves bit800 gate.
 events.clear();a.modelForm=3;engine.m22C_dragonCurrentQuadrant=1;a.groupFlags[0]=0x300;
 assert(a.reactToFormHit(2,engine));assert(events.front()=="animation:"+std::to_string(readSaturnU32(0x060AF980+4*a.modelForm)));assert(!(a.groupFlags[0]&0x300) && (a.groupFlags[2]&0x400) && shared.fb==1);
 assert(events.back()=="text:15");events.clear();a.groupFlags[0]|=0x800;assert(a.reactToFormHit(2,engine));assert(events.empty());
 // Form4 half threshold is not victory; full threshold prepares death and meter only.
 Shared finalShared;finalShared.cumulativeDamage=1750;Actor final;final.shared=&finalShared;final.modelForm=4;final.pendingDamage=1;
 finalShared.largeHP=1750;sEnemyLifeMeterTask finalMeter;finalMeter.m24=&finalShared.largeHP;final.meter=&finalMeter;
 events.clear();assert(final.updateDamage(engine));assert(finalShared.fb==7&&!finalShared.signal&&final.meter);
 finalShared.cumulativeDamage=3500;finalShared.largeHP=0;final.pendingDamage=1;final.formTimers.fill(30);
 assert(final.updateDamage(engine));assert(finalShared.signal==4 && final.meter==nullptr && final.flags==0x90000000);
 assert((final.formTimers==std::array<s16,4>{}));for(auto value:engine.m374_perQuadrantEnemyAltitude)assert(value==2);
 assert(finalMeter.m31==9 && *finalMeter.m24==0);
}
