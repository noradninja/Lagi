#include "lagi/garil_gigralyph_commands.h"
#include "lagi/native_two_model_morph.h"
#include "lagi/native_gigralyph_meter_transition.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
#include <cstring>
using u32=std::uint32_t;using s32=std::int32_t;using s16=std::int16_t;using u8=std::uint8_t;
using eBattleModes=int;
struct FP {s32 v{};FP()=default;FP(s32 n):v(n){}s32 asS32()const{return v;}FP& operator=(s32 n){v=n;return *this;}};
struct V:std::array<FP,3>{V()=default;V(std::initializer_list<s32> values){unsigned i=0;for(auto n:values)(*this)[i++]=n;}void zeroize(){for(auto& n:*this)n=0;}};
using sVec3_FP=V;
static V writeGigralyphVector(const lagi::GigralyphVec& v){return {v[0],v[1],v[2]};}
static std::vector<unsigned char> prg,common;
struct File{u32 getSaturnPtr(u32 a){return a;}}file;static auto *g_BTL_A5_2=&file,*gCommonFile=&file;
static u32 readSaturnU16(u32 a){auto i=a-0x06054000;return u32(prg.at(i))*256+prg.at(i+1);}
static u32 readSaturnU32(u32 a){return readSaturnU16(a)*65536u+readSaturnU16(a+2);}
static s16 readSaturnS16(u32 a){auto i=a-0x00200000;return lagi::gigralyphSignedWord(unsigned(common.at(i))*256+common.at(i+1));}
struct Grid{V m84_cameraRotationDelta{};};struct Overlay{Grid* m8_gridTask{};};struct Manager{Overlay* m10_battleOverlay{};}manager;static auto* gBattleManager=&manager;
struct Turn{int m0=11,m2=22,m4=33,m8=44;};
struct s_battleEngine {struct{bool m2000{},m20_battleIntroRunning{},m80{},m100_attackAnimationFinished{},m2_needToSortEnemiesByDistanceFromDragon{};}m188_flags;
 Turn turn;Turn* m3CC=&turn;unsigned m230{};V m418{},m424{},mC_battleCenter{},m1A0_battleAutoScrollDelta{},m1AC_battleAutoScrollDeltaBackup{};};
struct Shared {u8 command{},signal=1,route{},form=1,fa=1,fb=4,fc{},fd{},fe{},ff{},f5{},f8{};s16 cumulativeDamage{},largeHP=1000;};
static int battleMode{};static unsigned restored{},safety{},danger{},awards{};
static void battleEngine_SetBattleMode(int v){battleMode=v;}
static void battleEngine_displayAttackName(int n,int d,int a){assert((n==3||n==14)&&d==30&&!a);}
static void playSystemSoundEffect(int n){assert(n==0x73||n==0x75);}
static void battleEngine_enableAttackCamera(){}
static void sEnemyAttackCamera_updateSub0(int n){assert(n==1);}
static void battleEngine_setDesiredCameraPositionPointer(V*){}
static void battleEngine_setCurrentCameraPositionPointer(V*){}
static void battleEngine_resetCameraInterpolation(){}
static void battleEngine_restoreCameraDefault(){++restored;}
static void battleEngine_resetBattleCameraPreset(){}
static void battleEngine_FlagQuadrantBitForSafety(unsigned n){safety=n;}
static void battleEngine_FlagQuadrantBitForDanger(unsigned n){danger=n;}
static void battleEngineSub1_UpdateSub2(V*,const V&,const V&,const V&){}
static u32 randomNumber(){return 12345;}
static u32 performModulo2(u32 n,u32 r){return r%n;}
struct Controller {Shared shared;u8 mode=1;bool retired{};auto* getTask(){return this;}void markFinished(){retired=true;}
#include "../src/integration/lagi_gigralyph_controller_form1.inc"
#include "../src/integration/lagi_gigralyph_controller_completion.inc"
};
struct Model{unsigned steps{},interpolations{};};static void stepAnimation(Model* m){++m->steps;}
static void updateAndInterpolateAnimation(Model* m){++m->interpolations;}
struct Task{bool linked=true,finished{},deleting{};bool isFinished(){return finished;}bool isDeleting(){return deleting;}};
struct sEnemyLifeMeterTask{Task task;unsigned index{};s16* m24{};s16 saved{};u8 m31{};V* anchor{};};
namespace lagi::tasks {static Task* find_linked_work_area_task(sEnemyLifeMeterTask* m){return m->task.linked?&m->task:nullptr;}}
static sEnemyLifeMeterTask newMeters[2];static unsigned allocations{};
static sEnemyLifeMeterTask* createEnemyLifeMeterTask(V* anchor,int arg,s16* hp,int index){
 assert(!arg&&index==25+int(allocations)&&allocations<2);auto& m=newMeters[allocations++];
 m={};m.index=unsigned(index);m.m24=hp;m.anchor=anchor;*hp=readSaturnS16(0x0020179c+8*index);return &m;
}
struct Actor {
 Shared* shared{};u32 flags=0x80;unsigned modelForm=1,modelVariant=2;lagi::GigralyphCommand13 command13{};
 std::array<s16,4> formTimers{};s32 morphWeight=0x10000;lagi::GigralyphVec rotationOffset{-0x1c71c71,0,0};
 V meterAnchor{},cameraEyeRotation{},cameraTargetRotation{},cameraEyeVelocity{},cameraTargetVelocity{};
 bool mainDamageMeterRetired=true,auxDamageMeterRetired=true;
 std::array<Model,5> models{};sEnemyLifeMeterTask *meter{},*auxiliaryMeter{};unsigned hotpoints{},retireCalls{};
 bool failDetach{},failHotpoints{};const char* failureStage{};
 bool largeFailure(const char* stage){failureStage=stage;return false;}
 bool playDamageAnimation(unsigned i,u32 key,bool advance){assert(i>=1&&i<=3&&key&&!advance);return true;}
 bool playDamageAnimationTable(unsigned i,u32 table,bool advance){assert(i<5&&!advance&&readSaturnU32(table));return true;}
 bool setFormDragonAltitudes(s_battleEngine&,unsigned form){assert(form==2);return true;}
 bool updateFormBattleMotion(s_battleEngine& e){e.m1A0_battleAutoScrollDelta[2]=morphWeight;return true;}
 bool animationComplete(unsigned i){assert(i==4);return true;}
 bool replaceFormHotpoints(unsigned form){assert(form==2);++hotpoints;return !failHotpoints;}
 void resetCameraReferences(Grid&){}
 void finishCommand(){shared->command=0;command13.phase=0;formTimers[0]=0;}
 void stepAllFormAnimations(){for(auto& m:models)stepAnimation(&m);}
 bool releaseFormMeter(sEnemyLifeMeterTask*& m,u8 bits){++retireCalls;assert(bits==8&&m&&m->m24);if(failDetach)return false;
  m->saved=*m->m24;m->m24=&m->saved;m->anchor=nullptr;m->m31|=bits;m=nullptr;return true;}
#include "../src/integration/lagi_gigralyph_meter_transition.inc"
#include "../src/integration/lagi_gigralyph_command6.inc"
#include "../src/integration/lagi_gigralyph_form_transition1.inc"
};
int main(int argc,char** argv){
 assert(argc==3);auto load=[](const char* p){std::ifstream f(p,std::ios::binary);return std::vector<unsigned char>((std::istreambuf_iterator<char>(f)),{});};prg=load(argv[1]);common=load(argv[2]);
 assert(readSaturnS16(0x00201862)==0 && readSaturnS16(0x00201864)==2500 && readSaturnS16(0x0020186c)==2500);
 Grid grid;Overlay overlay{&grid};manager.m10_battleOverlay=&overlay;
 for(unsigned scenario=0;scenario<6;++scenario){
  allocations=restored=safety=danger=awards=0;Controller c;Actor a;a.shared=&c.shared;s_battleEngine e;sEnemyLifeMeterTask old;
  old.index=24;old.m24=&c.shared.largeHP;old.anchor=&a.meterAnchor;
  if(scenario!=0)a.meter=&old;
  if(scenario==2)old.m31=1; // already earned, not synthesized by replacement
  if(scenario==3)old.task.linked=false;
  if(scenario==4)a.failDetach=true;
  if(scenario==5)a.failHotpoints=true;
  c.stepControllerFirstForm(e);assert(c.shared.command==6&&c.mode==3&&c.shared.f5==3&&c.shared.fa==2&&battleMode==7&&c.shared.largeHP==2500);
  assert(a.stepCommand6(e)&&!a.command13.phase);e.m188_flags.m2000=true;
  unsigned frames=0,consumeSignals=0;u8 prevSignal=c.shared.signal;
  while(c.shared.command==6){c.completeControllerCommand(e);assert(a.stepCommand6(e));++frames;assert(frames<=351);if(c.shared.signal==5&&prevSignal!=5)++consumeSignals;prevSignal=c.shared.signal;}
  assert(frames==350&&consumeSignals==1&&!e.m188_flags.m100_attackAnimationFinished);
  c.completeControllerCommand(e);assert(c.shared.command==7&&c.shared.f5==4&&c.mode==3);
  bool okay=true;frames=0;
  while(c.shared.command==7&&okay){c.completeControllerCommand(e);okay=a.stepFirstFormTransition(e);assert(++frames<=126);}
  if(scenario>=4){assert(!okay&&!allocations&&!e.m188_flags.m100_attackAnimationFinished&&c.shared.command==7);
   assert(!std::strcmp(a.failureStage,scenario==4?"form2.old-meter":"form2.hotpoints"));continue;}
  assert(a.rotationOffset[0]==0);
  assert(okay&&frames==126&&a.modelForm==2&&a.morphWeight==0x10000&&a.hotpoints==1&&allocations==2);
  assert(!a.mainDamageMeterRetired&&!a.auxDamageMeterRetired);
  assert(a.meter==&newMeters[0]&&a.auxiliaryMeter==&newMeters[1]&&c.shared.largeHP==2500);
  assert(a.meter->m24==&c.shared.largeHP&&a.auxiliaryMeter->m24==&c.shared.largeHP);
  assert(a.retireCalls==unsigned(scenario==1||scenario==2));
  if(scenario==1||scenario==2){assert(old.m24==&old.saved&&old.saved==2500&&!old.anchor&&old.m31==(scenario==2?9:8));}
  if(scenario==3)assert(old.m31==0&&old.m24==&c.shared.largeHP); // no dereference/retirement of unlinked work area
  assert(restored==1&&safety==4&&danger==1&&e.m188_flags.m2_needToSortEnemiesByDistanceFromDragon);
  c.completeControllerCommand(e);assert(c.shared.form==2&&c.mode==4&&e.m188_flags.m100_attackAnimationFinished&&!c.retired&&e.m3CC->m2==60);
  assert(!c.shared.signal&&!c.shared.f5&&!c.shared.command&&!awards);
 }
}
