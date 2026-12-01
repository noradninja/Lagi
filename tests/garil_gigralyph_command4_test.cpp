#include "lagi/garil_gigralyph_commands.h"
#include "lagi/garil_gigra_particles.h"
#include <cassert>
#include <vector>
#include <fstream>
#include <iterator>
using u8=std::uint8_t;using u32=std::uint32_t;using s32=std::int32_t;using s16=std::int16_t;
struct FP{s32 value{};FP()=default;FP(s32 v):value(v){}s32 asS32()const{return value;}FP& operator=(s32 v){value=v;return *this;}};
struct V:std::array<FP,3>{void zeroize(){for(auto& v:*this)v=0;}};
static V writeGigralyphVector(const lagi::GigralyphVec& v){V o;for(unsigned i=0;i<3;++i)o[i]=v[i];return o;}
struct Interpolator{V mC_startValue{},m24_targetValue{},m0_currentValue{};s16 m38_interpolationLength{};};
static unsigned steps{};
struct Grid{V m28,m84_cameraRotationDelta;};struct Target{};struct Dragon{V m8_position;Target m8C;};struct TargetSystem{s32 m204_cameraMaxAltitude=0x5000;};
struct Overlay{Grid* m8_gridTask{};Dragon* m18_dragon{};TargetSystem* mC_targetSystem{};};struct Manager{Overlay* m10_battleOverlay{};}manager;static auto* gBattleManager=&manager;
struct s_battleEngine{struct{bool m2000{},m2_needToSortEnemiesByDistanceFromDragon{};}m188_flags;V m270_enemyAltitude{},m418{},m424{};unsigned m22C_dragonCurrentQuadrant=3;std::array<s32,4> m374_perQuadrantEnemyAltitude{};};
static unsigned begin{},preset{},reset{},restore{},text{},sound{},rng{},safety{},danger{},cameraUpdates{};
static void battleEngine_displayAttackName(int i,int d,int p){assert(i==7&&d==30&&!p);++text;}
static void battleEngine_enableAttackCamera(){++begin;}
static void sEnemyAttackCamera_updateSub0(int p){assert(p==1);++preset;}
static void battleEngine_setDesiredCameraPositionPointer(V*){}
static void battleEngine_setCurrentCameraPositionPointer(V*){}
static void battleEngine_resetCameraInterpolation(){++reset;}
static void battleEngine_restoreCameraDefault(){++restore;}
static void battleEngine_resetBattleCameraPreset(){}
static std::vector<lagi::GigraParticleSeed> particles;
struct Group{unsigned registered=1;struct{V m10_position{};}records[1];};
static std::vector<unsigned> locations;static unsigned attackMask{},sounds{};
static const V* expectedAnchor{};
static bool spawnGigralyphFallingObject(void*,const V* p,unsigned location){assert(p==expectedAnchor);locations.push_back(location);return true;}
static void battleEngine_FlagQuadrantBitForAttack(unsigned n){attackMask=n;}
static void battleEngine_FlagQuadrantBitForSafety(unsigned n){assert(n==0);++safety;}
static void battleEngine_FlagQuadrantBitForDanger(unsigned n){assert(n==0);++danger;}
static void playSystemSoundEffect(unsigned n){assert(n==0x6a);++sounds;}
static u32 randomNumber(){++rng;return 0;}
static u32 performModulo2(u32 n,u32 r){assert(n==0x2d82d8);return r%n;}
struct Data{u32 getSaturnPtr(u32 a){return a;}}data;static auto* g_BTL_A5_2=&data;
static std::vector<unsigned char> original;
static u8 readSaturnU8(u32 a){return original.at(a-0x06054000);}
struct CameraCall{V* output;const V* anchor;};static std::vector<CameraCall> cameraCalls;
static void battleEngineSub1_UpdateSub2(V* output,const V& anchor,const V&,const V&){cameraCalls.push_back({output,&anchor});}
struct Actor{
 lagi::GigralyphCommand13 command13{};std::array<s16,4> formTimers{};unsigned modelVariant=2;u8 completedProjectiles{};
 V meterAnchor{},cameraEyeRotation{},cameraTargetRotation{},cameraEyeVelocity{},cameraTargetVelocity{};unsigned command=8;std::array<Group,4> groups;
 void resetCameraReferences(Grid&){}
 void stepCommandCameraAngles(){for(unsigned i=0;i<3;++i)cameraEyeRotation[i]=lagi::formationAdd(cameraEyeRotation[i].asS32(),cameraEyeVelocity[i].asS32());}
 void finishCommand(){command=0;}
 #include "../src/integration/lagi_gigralyph_command4.inc"
};
int main(int argc,char** argv){
 assert(argc==2);std::ifstream file(argv[1],std::ios::binary);
 original.assign(std::istreambuf_iterator<char>(file),{});
 Grid grid;Dragon dragon;TargetSystem targets;Overlay overlay{&grid,&dragon,&targets};manager.m10_battleOverlay=&overlay;
 expectedAnchor=&dragon.m8_position;s_battleEngine engine;Actor a;
 assert(a.stepCommand4(engine)&&!text&&sounds==1&&rng==3&&a.formTimers[2]==110);
 assert(grid.m28[1].asS32()==0x1000&&grid.m84_cameraRotationDelta[0].asS32()==-0x16c16c);
 engine.m188_flags.m2000=true;assert(a.stepCommand4(engine)&&text==1&&a.command13.phase==1);
 assert((a.command13.camera418==lagi::GigralyphVec{0,0,-0x28000}));
 for(unsigned i=0;i<11;++i){assert(a.stepCommand4(engine));assert(a.command13.phase==1);}
 assert(a.stepCommand4(engine)&&a.command13.phase==2&&a.formTimers[1]==5);
 for(unsigned shot=0;shot<6;++shot) {
  for(unsigned i=0;i<11;++i){assert(a.stepCommand4(engine));assert(locations.size()==shot);}
  assert(a.stepCommand4(engine)&&locations.size()==shot+1);
  assert(locations.back()==readSaturnU8(0x060b0918+5-shot));
 }
 assert(a.command13.phase==3&&attackMask==15&&safety==1&&danger==1&&!restore);
 for(unsigned i=0;i<60;++i){assert(a.stepCommand4(engine));assert(a.command13.phase==3&&!restore);}
 assert(a.stepCommand4(engine)&&a.command13.phase==4&&restore==1);
 assert(a.stepCommand4(engine)&&!a.command);
}
