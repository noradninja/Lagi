#include "lagi/garil_gigralyph_commands.h"
#include "lagi/native_two_model_morph.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
using u32=std::uint32_t;using s32=std::int32_t;using s16=std::int16_t;
struct FP{s32 value{};FP()=default;FP(s32 v):value(v){}s32 asS32()const{return value;}FP& operator=(s32 v){value=v;return *this;}};
struct V:std::array<FP,3>{V()=default;V(std::initializer_list<s32> values){unsigned i=0;for(auto v:values)(*this)[i++]=v;}void zeroize(){for(auto& v:*this)v=0;}};
static std::vector<unsigned char> prg;
struct File{u32 getSaturnPtr(u32 a){return a;}}file;static auto* g_BTL_A5_2=&file;
static u32 readSaturnU32(u32 a){auto i=a-0x6054000;return u32(prg.at(i))*0x1000000+u32(prg.at(i+1))*65536+u32(prg.at(i+2))*256+prg.at(i+3);}
struct Grid{};struct Overlay{Grid* m8_gridTask{};};struct Manager{Overlay* m10_battleOverlay{};}manager;static auto* gBattleManager=&manager;
struct s_battleEngine{unsigned m230{};struct{bool m2000{},m2_needToSortEnemiesByDistanceFromDragon{};}m188_flags;V m1A0_battleAutoScrollDelta{},m1AC_battleAutoScrollDeltaBackup{},m418{},m424{};};
struct Model{unsigned index{},steps{},interpolations{};};
static void stepAnimation(Model* m){++m->steps;}

struct Meter{unsigned index{};};static Meter meters[2];static unsigned meterCount{};static std::vector<std::string> events;
static Meter* createEnemyLifeMeterTask(V*,int arg,s16* hp,int index){assert(!arg&&index==27&&meterCount<2);*hp=3500;events.push_back("meter:"+std::to_string(index));meters[meterCount].index=unsigned(index);return &meters[meterCount++];}
static void battleEngine_displayAttackName(int n,int duration,int arg){assert((n==3||n==5)&&duration==30&&!arg);events.push_back("text");}
static void playSystemSoundEffect(int n){assert(n==0x75);events.push_back("sound");}
static void battleEngine_setDesiredCameraPositionPointer(V*){}
static void battleEngine_setCurrentCameraPositionPointer(V*){}
static void battleEngine_resetCameraInterpolation(){events.push_back("bind");}
static void battleEngine_restoreCameraDefault(){events.push_back("restore");}
static void battleEngine_resetBattleCameraPreset(){}
static void battleEngine_FlagQuadrantBitForSafety(int n){assert(n==4||n==14);events.push_back("safe:"+std::to_string(n));}
static void battleEngine_FlagQuadrantBitForDanger(int n){assert(n==0||n==1);events.push_back("danger:"+std::to_string(n));}
static void battleEngine_enableAttackCamera(){}
static void sEnemyAttackCamera_updateSub0(int n){assert(n==1);}
struct Shared{unsigned fa=2;s16 largeHP{};};
struct Actor{
 Shared* shared{};unsigned flags{},modelVariant=2,modelForm=3,command=7;lagi::GigralyphCommand13 command13{};
 std::array<s16,4> formTimers{};s32 morphWeight=0x10000;struct{lagi::GigralyphVec velocity{};}motion;
 V meterAnchor{},cameraEyeRotation{},cameraEyeVelocity{},cameraTargetRotation{},cameraTargetVelocity{};std::array<Model,5> models{{{0},{1},{2},{3},{4}}};
 bool mainDamageMeterRetired=true,auxDamageMeterRetired=true;
 Meter *meter{},*auxiliaryMeter{};unsigned cameraAngles{},cameraUpdates{},battleMotion{},hotpointChanges{};bool complete{},failHotpoints{};
 void stepCommandCameraAngles(){++cameraAngles;}
 void updateCenterCommandCamera(s_battleEngine&){++cameraUpdates;}
 bool setFormDragonAltitudes(s_battleEngine&,unsigned form){assert(form==2||form==4);events.push_back("altitudes");return true;}
 bool playDamageAnimationTable(unsigned index,u32 table,bool step){assert(index<5&&!step);events.push_back("animation:"+std::to_string(index)+":"+std::to_string(readSaturnU32(table)));return true;}
 bool updateFormBattleMotion(s_battleEngine& e){++battleMotion;e.m1A0_battleAutoScrollDelta[2]=morphWeight;return true;}
 bool animationComplete(unsigned index){assert(index==4);return complete;}
 bool replaceFormHotpoints(unsigned form){assert(form==2||form==4);++hotpointChanges;events.push_back("hotpoints");return !failHotpoints;}
 void resetCameraReferences(Grid&){}
 void finishCommand(){command=0;command13.phase=0;formTimers[0]=0;}
 void stepAllFormAnimations(){for(auto& m:models)stepAnimation(&m);}
 #include "../src/integration/lagi_gigralyph_form_transition2.inc"
};
int main(int argc,char** argv){
 assert(argc==2);std::ifstream f(argv[1],std::ios::binary);prg.assign(std::istreambuf_iterator<char>(f),{});
 Grid grid;Overlay overlay{&grid};manager.m10_battleOverlay=&overlay;
 for(unsigned variant:{2u,4u}) {
  Shared shared;shared.fa=variant;Actor a;a.shared=&shared;s_battleEngine engine;events.clear();meterCount=0;
  assert(a.stepThirdFormTransition(engine));assert(!a.command13.phase&&events.empty()&&a.models[0].steps==1);
  engine.m188_flags.m2000=true;assert(a.stepThirdFormTransition(engine));assert(a.command13.phase==1&&a.modelVariant==variant&&events.size()==9);
  assert(events[0]=="altitudes"&&events[1]=="text"&&events[2].find("animation:4:")==0&&events[6].find("animation:0:")==0&&events[7]=="sound"&&events[8]=="bind");
  assert(events[2]=="animation:4:"+std::to_string(readSaturnU32((variant==4?0x060AF950:0x060AF930)+12)));
  assert(events[6]=="animation:0:"+std::to_string(readSaturnU32(variant==4?0x060AFE58:0x060AFE50)));
  assert(a.cameraEyeRotation[1].asS32()==0x2000000&&a.cameraEyeVelocity[1].asS32()==-0x51eb8);
  events.clear();a.complete=true;unsigned frames=0;while(a.command13.phase==1){assert(a.stepThirdFormTransition(engine));assert(++frames<=101);}
  assert(frames==101&&a.morphWeight==0&&a.battleMotion==101&&events.size()==5&&events[4]=="animation:0:"+std::to_string(readSaturnU32(variant==4?0x060AFE44:0x060AFE38)));
  events.clear();for(unsigned i=0;i<11;++i)assert(a.stepThirdFormTransition(engine));assert(a.command13.phase==2&&!a.hotpointChanges);
  assert(a.stepThirdFormTransition(engine));assert(a.command13.phase==3&&a.modelForm==variant&&a.morphWeight==0x10000&&a.models[1].interpolations==0);
  assert(a.mainDamageMeterRetired==(variant!=4)&&a.auxDamageMeterRetired);
  if(variant==4)assert((events==std::vector<std::string>{"hotpoints","meter:27","safe:14","danger:1","restore"})&&meterCount==1&&shared.largeHP==3500);
  else assert((events==std::vector<std::string>{"hotpoints","safe:4","danger:1","restore"})&&!meterCount&&!a.meter);
  assert(a.stepThirdFormTransition(engine));assert(!a.command&&engine.m188_flags.m2_needToSortEnemiesByDistanceFromDragon);
 }
}
