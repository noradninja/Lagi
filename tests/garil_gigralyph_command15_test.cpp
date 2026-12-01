#include "lagi/garil_gigralyph_commands.h"
#include "lagi/garil_gigralyph_ambient.h"
#include <cassert>
#include <vector>
using u32=std::uint32_t;using s32=std::int32_t;using s16=std::int16_t;
struct FP{s32 v{};FP()=default;FP(s32 x):v(x){}s32 asS32()const{return v;}FP& operator=(s32 x){v=x;return *this;}};
struct V:std::array<FP,3>{void zeroize(){for(auto& v:*this)v=0;}};
static lagi::GigralyphVec readGigralyphVector(const V& v){return {v[0].v,v[1].v,v[2].v};}
static V writeGigralyphVector(const lagi::GigralyphVec& v){V o;for(unsigned i=0;i<3;++i)o[i]=v[i];return o;}
struct Grid{V m84_cameraRotationDelta;};struct Target{s32 m204_cameraMaxAltitude=0x10000;};
struct Overlay{Grid* m8_gridTask;Target* mC_targetSystem;};struct Manager{Overlay* m10_battleOverlay;}manager;static auto* gBattleManager=&manager;
struct Data{u32 getSaturnPtr(u32 a){return a;}}data;static auto* g_BTL_A5_2=&data;
struct s_battleEngine{V mC_battleCenter,m418,m424;};
struct Interpolator{V mC_startValue,m24_targetValue,m0_currentValue;s16 m38_interpolationLength{};};
static unsigned tween{},camera{},begin{},restore{},dialogue{},rng{};
static std::vector<unsigned> sounds,animations;
static void vec2FPInterpolator_Init(Interpolator* p){assert(p->m38_interpolationLength==200);p->m0_currentValue=p->mC_startValue;}
static bool vec2FPInterpolator_Step(Interpolator* p){++tween;p->m0_currentValue[1]=tween==200?p->m24_targetValue[1].v:123;return tween==200;}
static void battleEngineSub1_UpdateSub2(V*,const V&,const V&,const V&){++camera;}
static void battleEngine_enableAttackCamera(){++begin;}
static void sEnemyAttackCamera_updateSub0(int p){assert(p==1);}
static void battleEngine_setDesiredCameraPositionPointer(V*){}
static void battleEngine_setCurrentCameraPositionPointer(V*){}
static void battleEngine_resetCameraInterpolation(){}
static void battleEngine_restoreCameraDefault(){++restore;}
static void battleEngine_resetBattleCameraPreset(){}
static void playSystemSoundEffect(unsigned s){sounds.push_back(s);}
static u32 randomNumber(){++rng;return 0;}
static u32 performModulo2(u32 n,u32 r){assert(n);return r%n;}
static bool spawnGigraParticle(void*,const lagi::GigraParticleSeed&){assert(false);return false;}
struct sFormationIntroEffectTask{};
template<class T>void createSubTaskWithArg(void*,u32 a){assert(a==0x060b0920);++dialogue;}
struct Group{unsigned registered=1;struct{V m10_position;}records[1];};
struct Shared{unsigned signal{};};
struct Actor{
 lagi::GigralyphCommand13 command13;std::array<s16,4> formTimers{};Interpolator altitudeTween;
 V cameraEyeRotation,cameraTargetRotation,cameraEyeVelocity,cameraTargetVelocity,meterAnchor;
 struct{lagi::GigralyphVec desired{};}motion;std::array<Group,4> groups;Shared storage;Shared* shared=&storage;bool finished{};
 void resetCameraReferences(Grid&){}
 void stepCommandCameraAngles(){for(unsigned i=0;i<3;++i)cameraEyeRotation[i]=lagi::formationAdd(cameraEyeRotation[i].v,cameraEyeVelocity[i].v);}
 bool playDamageAnimationTable(unsigned i,u32 a,bool step){assert(!step);animations.push_back(i);assert(a==(i?0x060af970+4*(i-1):0x060afe60));return true;}
 void finishCommand(){finished=true;}
 #include "../src/integration/lagi_gigralyph_command15.inc"
};
int main(){
 Grid grid;Target target;Overlay overlay{&grid,&target};manager.m10_battleOverlay=&overlay;
 s_battleEngine engine;engine.mC_battleCenter[1]=0x2000;Actor a;
 assert(a.stepCommand15(engine)&&begin==1&&camera==2&&a.command13.phase==1);
 assert(a.altitudeTween.m24_targetValue[1].v==0xe000);
 for(unsigned i=0;i<199;++i){assert(a.stepCommand15(engine));assert(!a.shared->signal&&!dialogue);}
 assert(a.stepCommand15(engine)&&dialogue==1&&a.command13.phase==2);
 assert((animations==std::vector<unsigned>{4,3,2,1,0}));
 assert((sounds==std::vector<unsigned>{0x6a,0x6b}));
 assert(a.motion.desired[1]==0xe000&&rng==803); // 200 selections x4, then impulse x3
 for(unsigned i=0;i<60;++i){assert(a.stepCommand15(engine));assert(a.command13.phase==2);}
 assert(a.stepCommand15(engine)&&a.command13.phase==3&&!a.motion.desired[2]);
 for(unsigned i=0;i<319;++i){assert(a.stepCommand15(engine));assert(!a.shared->signal&&!restore);}
 assert(a.stepCommand15(engine)&&a.shared->signal==0xff&&restore==1&&a.command13.phase==4);
 assert(a.motion.desired[2]==0x280000&&!a.finished);
 assert(a.stepCommand15(engine)&&a.finished);
}
