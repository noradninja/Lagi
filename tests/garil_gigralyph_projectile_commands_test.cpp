#include "lagi/garil_gigralyph_commands.h"
#include "lagi/garil_gigra_particles.h"
#include <cassert>
#include <vector>
using u8=std::uint8_t;using u32=std::uint32_t;using s32=std::int32_t;using s16=std::int16_t;
struct FP{s32 value{};FP()=default;FP(s32 v):value(v){}s32 asS32()const{return value;}FP& operator=(s32 v){value=v;return *this;}};
struct V:std::array<FP,3>{void zeroize(){for(auto& v:*this)v=0;}};
static V writeGigralyphVector(const lagi::GigralyphVec& v){V o;for(unsigned i=0;i<3;++i)o[i]=v[i];return o;}
struct Interpolator{V mC_startValue{},m24_targetValue{},m0_currentValue{};s16 m38_interpolationLength{};};
static unsigned steps{};
struct Grid{};struct Target{};struct Dragon{V m8_position;Target m8C;};struct TargetSystem{s32 m204_cameraMaxAltitude=0x5000;};
struct Overlay{Grid* m8_gridTask{};Dragon* m18_dragon{};TargetSystem* mC_targetSystem{};};struct Manager{Overlay* m10_battleOverlay{};}manager;static auto* gBattleManager=&manager;
struct s_battleEngine{struct{bool m2000{},m2_needToSortEnemiesByDistanceFromDragon{};}m188_flags;V m270_enemyAltitude{},m418{},m424{};unsigned m22C_dragonCurrentQuadrant=3;std::array<s32,4> m374_perQuadrantEnemyAltitude{};};
static unsigned begin{},preset{},reset{},restore{},text{},sound{},rng{},safety{},danger{},cameraUpdates{};
static void battleEngine_displayAttackName(int i,int d,int p){assert((i==12||i==16)&&d==30&&!p);++text;}
static void battleEngine_enableAttackCamera(){++begin;}
static void sEnemyAttackCamera_updateSub0(int p){assert(p==1);++preset;}
static void battleEngine_setDesiredCameraPositionPointer(V*){}
static void battleEngine_setCurrentCameraPositionPointer(V*){}
static void battleEngine_resetCameraInterpolation(){++reset;}
static void battleEngine_restoreCameraDefault(){++restore;}
static void battleEngine_resetBattleCameraPreset(){}
static std::vector<lagi::GigraParticleSeed> particles;
struct Group{unsigned registered=1;struct{V m10_position{};}records[1];};
static unsigned shots{},shotKind{},attackMask{};
static const V* expectedSource{};
static bool spawnGigralyphProjectile(void*,const V* source,Target*,unsigned kind){assert(source==expectedSource);++shots;shotKind=kind;return true;}
static void battleEngine_FlagQuadrantBitForAttack(unsigned mask){attackMask=mask;}
struct CameraCall{V* output;const V* anchor;};static std::vector<CameraCall> cameraCalls;
static void battleEngineSub1_UpdateSub2(V* output,const V& anchor,const V&,const V&){cameraCalls.push_back({output,&anchor});}
struct Actor{
 lagi::GigralyphCommand13 command13{};std::array<s16,4> formTimers{};unsigned modelForm=2,modelVariant=1;u8 completedProjectiles{};
 V meterAnchor{},cameraEyeRotation{},cameraTargetRotation{},cameraEyeVelocity{},cameraTargetVelocity{};unsigned command=8;std::array<Group,4> groups;
 void resetCameraReferences(Grid&){}
 void stepCommandCameraAngles(){for(unsigned i=0;i<3;++i)cameraEyeRotation[i]=lagi::formationAdd(cameraEyeRotation[i].asS32(),cameraEyeVelocity[i].asS32());}
 void finishCommand(){command=0;}
 #include "../src/integration/lagi_gigralyph_projectile_commands.inc"
};
int main(){
 Grid grid;Dragon dragon;TargetSystem targets;Overlay overlay{&grid,&dragon,&targets};manager.m10_battleOverlay=&overlay;
 for(unsigned variant:{2u,3u,4u}) {
  const bool heavy=variant!=2;const unsigned count=heavy?(variant==4?10:8):4,cadence=heavy?4:7;
  shots=0;restore=0;text=0;attackMask=0;cameraCalls.clear();Actor a;a.modelForm=variant;
  expectedSource=&a.groups[0].records[0].m10_position;
  s_battleEngine engine;engine.m22C_dragonCurrentQuadrant=variant==4?2:0;
  assert(a.stepProjectileCommand(engine,heavy)&&!text);engine.m188_flags.m2000=true;
  assert(a.stepProjectileCommand(engine,heavy)&&text==1&&a.command13.phase==1);
  assert(unsigned(a.formTimers[1])==count&&unsigned(a.formTimers[2])==count);
  assert(a.command13.camera418[1]==(variant==4?0x14000:0x28000));
  unsigned passes=0;
  while(a.command13.phase==1){assert(a.stepProjectileCommand(engine,heavy));assert(++passes<100);assert(shots<=count);}
  assert(shots==count&&shotKind==unsigned(heavy)&&passes==cadence*(count+1));
  assert(!a.completedProjectiles&&!restore&&a.command13.phase==2);
  a.formTimers[0]=49;
  assert(a.stepProjectileCommand(engine,heavy));
  assert(cameraCalls[cameraCalls.size()-2].output==&engine.m424&&cameraCalls[cameraCalls.size()-2].anchor==&a.meterAnchor);
  assert(a.stepProjectileCommand(engine,heavy));
  assert(cameraCalls[cameraCalls.size()-2].anchor==&dragon.m8_position);
  assert((a.command13.camera448==lagi::GigralyphVec{0,0,-0xa000}));
  a.completedProjectiles=u8(count-1);assert(a.stepProjectileCommand(engine,heavy)&&!restore);
  a.completedProjectiles=u8(count);assert(a.stepProjectileCommand(engine,heavy)&&restore==1&&a.command13.phase==3);
  assert(attackMask==(heavy?4u:14u)&&!a.completedProjectiles);
  assert(a.formTimers[0]==(heavy?53:0));
  assert(a.stepProjectileCommand(engine,heavy)&&!a.command);
 }
}
