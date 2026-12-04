#include "lagi/garil_gigralyph_commands.h"
#include "lagi/garil_gigra_particles.h"
#include <cassert>
#include <vector>
using u32=std::uint32_t;using s32=std::int32_t;using s16=std::int16_t;
struct FP{s32 value{};FP()=default;FP(s32 v):value(v){}s32 asS32()const{return value;}FP& operator=(s32 v){value=v;return *this;}};
struct V:std::array<FP,3>{void zeroize(){for(auto& v:*this)v=0;}};
static lagi::GigralyphVec readGigralyphVector(const V& v){return {v[0].asS32(),v[1].asS32(),v[2].asS32()};}
static V writeGigralyphVector(const lagi::GigralyphVec& v){V o;for(unsigned i=0;i<3;++i)o[i]=v[i];return o;}
struct Interpolator{V mC_startValue{},m24_targetValue{},m0_currentValue{};s16 m38_interpolationLength{};};
static unsigned steps{};
static void vec2FPInterpolator_Init(Interpolator* p){assert(p->m38_interpolationLength==30);p->m0_currentValue=p->mC_startValue;}
static bool vec2FPInterpolator_Step(Interpolator* p){++steps;p->m0_currentValue[1]=steps==1?123:p->m24_targetValue[1].asS32();return steps==2;}
struct Grid{};struct Dragon{V m8_position;};struct TargetSystem{s32 m204_cameraMaxAltitude=0x5000;};
struct Overlay{Grid* m8_gridTask{};Dragon* m18_dragon{};TargetSystem* mC_targetSystem{};};struct Manager{Overlay* m10_battleOverlay{};}manager;static auto* gBattleManager=&manager;
struct Data{u32 getSaturnPtr(u32 a){return a;}}data;static auto* g_BTL_A5_2=&data;
static s32 readSaturnS32(u32 a){assert(a==0x060afdf8);return -0x2000;}
static FP FP_Div(s32 a,s32 b){assert(b==0x3c0000);return s32((std::int64_t(a)*65536)/b);}
struct s_battleEngine{struct{bool m2000{},m2_needToSortEnemiesByDistanceFromDragon{};}m188_flags;V m270_enemyAltitude{},m418{},m424{},mC_battleCenter{};unsigned m22C_dragonCurrentQuadrant=3;std::array<s32,4> m374_perQuadrantEnemyAltitude{};};
static unsigned begin{},preset{},reset{},restore{},text{},sound{},rng{},safety{},danger{},cameraUpdates{};

static void battleEngine_enableAttackCamera(){++begin;}
static void sEnemyAttackCamera_updateSub0(int p){assert(p==1);++preset;}
static void battleEngine_setDesiredCameraPositionPointer(V*){}
static void battleEngine_setCurrentCameraPositionPointer(V*){}
static void battleEngine_resetCameraInterpolation(){++reset;}
static void battleEngine_restoreCameraDefault(){++restore;}
static void battleEngine_resetBattleCameraPreset(){}
static void playSystemSoundEffect(int i){assert(i==0x68);++sound;}
static void battleEngine_FlagQuadrantBitForSafety(int i){assert(i==0||i==4);++safety;}
static void battleEngine_FlagQuadrantBitForDanger(int i){assert(i==0||i==1);++danger;}
static u32 randomNumber(){++rng;return 0;}
static u32 performModulo2(u32 n,u32 r){assert(n==1);return r%n;}
static std::vector<lagi::GigraParticleSeed> particles;
static bool spawnGigraParticle(void*,const lagi::GigraParticleSeed& p){particles.push_back(p);return true;}
struct Group{unsigned registered=1;struct{V m10_position{};}records[1];};
static void battleEngineSub1_UpdateSub2(V*,const V&,const V&,const V&){++cameraUpdates;}
struct Actor{
 lagi::GigralyphCommand13 command13{};std::array<s16,4> formTimers{};Interpolator altitudeTween;struct{lagi::GigralyphVec velocity{5,6,7};}motion;lagi::GigralyphVec rotationOffset{123,456,789};
 V meterAnchor{},cameraEyeRotation{},cameraTargetRotation{},cameraEyeVelocity{},cameraTargetVelocity{};unsigned flags=0x80,command=5,modelForm=1,modelVariant=4;s32 cameraEyeOffsetVelocity{};std::array<Group,4> groups;
 void resetCameraReferences(Grid&){}
 void finishCommand(){command=0;command13.phase=0;formTimers[0]=0;}
 #include "../src/integration/lagi_gigralyph_command5.inc"
};
int main(){
 Grid grid;Dragon dragon;TargetSystem targets;Overlay overlay{&grid,&dragon,&targets};manager.m10_battleOverlay=&overlay;
 for(unsigned variant:{1u,2u}) {
  steps=0;sound=0;rng=0;cameraUpdates=0;particles.clear();
  s_battleEngine engine;engine.m270_enemyAltitude[1]=0x8000;engine.mC_battleCenter[1]=0x1000;Actor a;a.modelForm=variant;
  a.groups[1].records[0].m10_position[1]=1;
  assert(a.stepCommand5(engine)&&!sound);engine.m188_flags.m2000=true;assert(a.stepCommand5(engine));
  assert(sound==1&&a.command13.phase==1&&!(a.flags&0x80));
  assert(a.altitudeTween.mC_startValue[1].asS32()==0x8000&&a.altitudeTween.m24_targetValue[1].asS32()==0x3000);
  assert((a.motion.velocity==lagi::GigralyphVec{5,6,7}));
  assert(a.rotationOffset[0]==(variant==1?-0x1c71c71:0)&&a.rotationOffset[1]==456&&a.rotationOffset[2]==789);
  assert((a.command13.camera418==lagi::GigralyphVec{0,0x22000,0}));
  const auto initial=a.command13.camera418[1];const auto velocity=a.cameraEyeOffsetVelocity;
  assert(a.stepCommand5(engine)&&steps==1&&engine.m270_enemyAltitude[1].asS32()==123);
  assert(a.command13.camera418[1]==initial+velocity&&particles.size()==3&&rng==4);
  assert(a.stepCommand5(engine)&&steps==2&&a.command13.phase==2&&sound==2);
  for(auto h:engine.m374_perQuadrantEnemyAltitude)assert(h==123);
  assert(engine.m270_enemyAltitude[1].asS32()==0x3000&&particles.size()==6&&rng==8);
  assert(a.stepCommand5(engine)&&!a.command&&engine.m188_flags.m2_needToSortEnemiesByDistanceFromDragon);
 }
}
