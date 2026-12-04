#include "lagi/garil_gigralyph_commands.h"
#include "lagi/garil_gigra_particles.h"
#include <cassert>
#include <vector>
using u32=std::uint32_t;using s32=std::int32_t;using s16=std::int16_t;
struct FP{s32 value{};FP()=default;FP(s32 v):value(v){}s32 asS32()const{return value;}FP& operator=(s32 v){value=v;return *this;}};
struct V:std::array<FP,3>{void zeroize(){for(auto& v:*this)v=0;}};
static lagi::GigralyphVec readGigralyphVector(const V& v){return {v[0].asS32(),v[1].asS32(),v[2].asS32()};}
struct Interpolator{V mC_startValue{},m24_targetValue{},m0_currentValue{};s16 m38_interpolationLength{};};
static unsigned steps{};
static void vec2FPInterpolator_Init(Interpolator* p){assert(p->m38_interpolationLength==30);p->m0_currentValue=p->mC_startValue;}
static bool vec2FPInterpolator_Step(Interpolator* p){++steps;p->m0_currentValue[1]=steps==1?123:p->m24_targetValue[1].asS32();return steps==2;}
struct Grid{};struct Dragon{};struct TargetSystem{s32 m204_cameraMaxAltitude=0x5000;};
struct Overlay{Grid* m8_gridTask{};Dragon* m18_dragon{};TargetSystem* mC_targetSystem{};};struct Manager{Overlay* m10_battleOverlay{};}manager;static auto* gBattleManager=&manager;
struct s_battleEngine{struct{bool m2000{},m2_needToSortEnemiesByDistanceFromDragon{};}m188_flags;V m270_enemyAltitude{},m418{},m424{};unsigned m22C_dragonCurrentQuadrant=3;std::array<s32,4> m374_perQuadrantEnemyAltitude{};};
static unsigned begin{},preset{},reset{},restore{},text{},sound{},rng{},safety{},danger{},cameraUpdates{};
static void battleEngine_displayAttackName(int i,int d,int p){assert(i==13&&d==30&&!p);++text;}
static void battleEngine_enableAttackCamera(){++begin;}
static void sEnemyAttackCamera_updateSub0(int p){assert(p==1);++preset;}
static void battleEngine_setDesiredCameraPositionPointer(V*){}
static void battleEngine_setCurrentCameraPositionPointer(V*){}
static void battleEngine_resetCameraInterpolation(){++reset;}
static void battleEngine_restoreCameraDefault(){++restore;}
static void battleEngine_resetBattleCameraPreset(){}
static void playSystemSoundEffect(int i){assert(i==0x68);++sound;}
static void battleEngine_FlagQuadrantBitForSafety(int i){assert(i==15);++safety;}
static void battleEngine_FlagQuadrantBitForDanger(int i){assert(i==0);++danger;}
static u32 randomNumber(){++rng;return 0;}
static u32 performModulo2(u32 n,u32 r){assert(n==1);return r%n;}
static std::vector<lagi::GigraParticleSeed> particles;
static bool spawnGigraParticle(void*,const lagi::GigraParticleSeed& p){particles.push_back(p);return true;}
struct Group{unsigned registered=1;struct{V m10_position{};}records[1];};
struct Actor{
 lagi::GigralyphCommand13 command13{};std::array<s16,4> formTimers{};Interpolator altitudeTween;struct{lagi::GigralyphVec velocity{5,6,7};}motion;lagi::GigralyphVec rotationOffset{123,456,789};
 V cameraEyeRotation{},cameraTargetRotation{},cameraEyeVelocity{},cameraTargetVelocity{};unsigned flags{},command=3;std::array<Group,4> groups;
 void resetCameraReferences(Grid&){}
 void updateCommandCamera(s_battleEngine&,const lagi::GigralyphVec& eye,const lagi::GigralyphVec& target){assert((eye==lagi::GigralyphVec{0,0x28000,-0x3c000})&&target==lagi::GigralyphVec{});++cameraUpdates;}
 void finishCommand(){command=0;command13.phase=0;formTimers[0]=0;}
 #include "../src/integration/lagi_gigralyph_command3.inc"
};
int main(){
 Grid grid;Dragon dragon;TargetSystem targets;Overlay overlay{&grid,&dragon,&targets};manager.m10_battleOverlay=&overlay;
 s_battleEngine engine;engine.m270_enemyAltitude[1]=0x8000;Actor a;
 a.groups[0].records[0].m10_position[0]=10;a.groups[0].records[0].m10_position[2]=20;
 a.groups[1].records[0].m10_position[1]=1; // Above ground: still consumes selection RNG.
 assert(a.stepCommand3(engine)&&!text);engine.m188_flags.m2000=true;assert(a.stepCommand3(engine));
 assert(text==1&&begin==1&&preset==1&&reset==1&&cameraUpdates==1&&a.command13.phase==1);
 assert(a.altitudeTween.mC_startValue[1].asS32()==0x8000&&a.altitudeTween.m24_targetValue[1].asS32()==-0x5000);
 assert((a.motion.velocity==lagi::GigralyphVec{5,6,7} && a.rotationOffset==lagi::GigralyphVec{0,456,789})&&a.cameraEyeRotation[1].asS32()==0xc000000);
 assert(a.stepCommand3(engine));assert(engine.m270_enemyAltitude[1].asS32()==123&&rng==4&&particles.size()==3);
 assert((particles[0].position==lagi::GigralyphVec{10,0,20})&&particles[0].type==11&&particles[0].velocity==lagi::GigralyphVec{});
 assert(a.stepCommand3(engine));assert(a.command13.phase==2&&restore==1&&sound==1&&safety==1&&danger==1&&rng==8&&particles.size()==6);
 for(auto v:engine.m374_perQuadrantEnemyAltitude)assert(v==123); // OLD altitude before publishing endpoint.
 assert(engine.m270_enemyAltitude[1].asS32()==-0x5000&&(a.flags&0x80));
 assert(a.stepCommand3(engine));assert(!a.command&&engine.m188_flags.m2_needToSortEnemiesByDistanceFromDragon);
}
