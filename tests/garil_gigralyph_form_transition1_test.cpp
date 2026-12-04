#include "lagi/garil_gigralyph_commands.h"
#include "lagi/native_two_model_morph.h"
#include "lagi/garil_gigralyph_pose_runtime.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
using u32=std::uint32_t;using s32=std::int32_t;using s16=std::int16_t;
struct FP{s32 value{};FP()=default;FP(s32 v):value(v){}s32 asS32()const{return value;}FP& operator=(s32 v){value=v;return *this;}};
struct V:std::array<FP,3>{};
static std::vector<unsigned char> prg;
struct File{u32 getSaturnPtr(u32 a){return a;}}file;static auto* g_BTL_A5_2=&file;
static u32 readSaturnU32(u32 a){auto i=a-0x6054000;return u32(prg.at(i))*0x1000000+u32(prg.at(i+1))*65536+u32(prg.at(i+2))*256+prg.at(i+3);}
struct Grid{};struct Overlay{Grid* m8_gridTask{};};struct Manager{Overlay* m10_battleOverlay{};}manager;static auto* gBattleManager=&manager;
struct s_battleEngine{unsigned m230{};struct{bool m2_needToSortEnemiesByDistanceFromDragon{};}m188_flags;V m1A0_battleAutoScrollDelta{},m1AC_battleAutoScrollDeltaBackup{},m418{},m424{};};
struct Model{unsigned index{},steps{},interpolations{};};
static void stepAnimation(Model* m){++m->steps;}
static void updateAndInterpolateAnimation(Model* m){++m->interpolations;}
struct Meter{unsigned index{};};static Meter meters[2];static unsigned meterCount{};static std::vector<std::string> events;
static Meter* createEnemyLifeMeterTask(V*,int arg,s16* hp,int index){assert(!arg&&(index==25||index==26)&&meterCount<2);*hp=2500;events.push_back("meter:"+std::to_string(index));meters[meterCount].index=unsigned(index);return &meters[meterCount++];}
static void battleEngine_displayAttackName(int n,int duration,int arg){assert(n==3&&duration==30&&!arg);events.push_back("text");}
static void playSystemSoundEffect(int n){assert(n==0x75);events.push_back("sound");}
static void battleEngine_setDesiredCameraPositionPointer(V*){}
static void battleEngine_setCurrentCameraPositionPointer(V*){}
static void battleEngine_resetCameraInterpolation(){events.push_back("bind");}
static void battleEngine_restoreCameraDefault(){events.push_back("restore");}
static void battleEngine_resetBattleCameraPreset(){}
static void battleEngine_FlagQuadrantBitForSafety(int n){assert(n==4);events.push_back("safe");}
static void battleEngine_FlagQuadrantBitForDanger(int n){assert(n==1);events.push_back("danger");}
struct Shared{unsigned fa=2;s16 largeHP{};};
struct Actor{
 Shared* shared{};unsigned flags{},modelVariant=2,modelForm=1,command=7;lagi::GigralyphCommand13 command13{};
 std::array<s16,4> formTimers{};s32 morphWeight=0x10000;lagi::GigralyphInitialMotion motion{};
 lagi::GigralyphVec rotationOffset{-0x1c71c71,0,0},rotation{-0x1c71c71,0,0},rotationVelocity{};u32 bobPhase{};
 V meterAnchor{},cameraEyeRotation{},cameraEyeVelocity{};std::array<Model,5> models{{{0},{1},{2},{3},{4}}};
 bool mainDamageMeterRetired=true,auxDamageMeterRetired=true;
 Meter *meter{},*auxiliaryMeter{};unsigned cameraAngles{},cameraUpdates{},battleMotion{},hotpointChanges{};bool complete{},failHotpoints{};
 void stepCommandCameraAngles(){++cameraAngles;}
 void updateCenterCommandCamera(s_battleEngine&){++cameraUpdates;}
 bool setFormDragonAltitudes(s_battleEngine&,unsigned form){assert(form==2);events.push_back("altitudes");return true;}
 bool playDamageAnimationTable(unsigned index,u32 table,bool step){assert(index<5&&!step);events.push_back("animation:"+std::to_string(index)+":"+std::to_string(readSaturnU32(table)));return true;}
 bool updateFormBattleMotion(s_battleEngine& e){++battleMotion;e.m1A0_battleAutoScrollDelta[2]=morphWeight;return true;}
 bool animationComplete(unsigned index){assert(index==4);return complete;}
 bool replaceFormHotpoints(unsigned form){assert(form==2);++hotpointChanges;events.push_back("hotpoints");return !failHotpoints;}
 bool retireSupersededFormMeter(Meter*& value){if(value){events.push_back("retire:"+std::to_string(value->index));value=nullptr;}return true;}
 bool largeFailure(const char*){return false;}
 void resetCameraReferences(Grid&){}
 void finishCommand(){command=0;command13.phase=0;formTimers[0]=0;}
 void stepAllFormAnimations(){for(auto& m:models)stepAnimation(&m);}
 #include "../src/integration/lagi_gigralyph_form_transition1.inc"
};
int main(int argc,char** argv){
 assert(argc==2);std::ifstream f(argv[1],std::ios::binary);prg.assign(std::istreambuf_iterator<char>(f),{});
 Grid grid;Overlay overlay{&grid};manager.m10_battleOverlay=&overlay;Shared shared;Actor a;a.shared=&shared;s_battleEngine engine;Meter old{24};a.meter=&old;
 for(unsigned i=0;i<11;++i)assert(a.stepFirstFormTransition(engine));assert(!a.command13.phase&&events.empty());
 assert(a.stepFirstFormTransition(engine));assert(a.command13.phase==1&&engine.m230==2&&a.modelVariant==2&&(a.flags&0x10));
 assert(events.size()==8&&events.front()=="text"&&events[1]=="altitudes"&&events[2].find("animation:4:")==0&&events.back()=="bind");
 // The actual body and angular callbacks follow the command in 0605B0A2.
 // A neutral positional spring stays neutral throughout all 101 morph
 // updates. Old code injected -29 million into its X velocity each pass.
 a.motion.local={};a.motion.desired={};a.motion.velocity={};
 auto checkedMorph=[&](){
  const auto before=a.motion.velocity;
  assert(a.stepFirstFormTransition(engine));
  assert(a.motion.velocity==before);
  const auto weight=std::max(a.morphWeight,0);
  const auto product=std::int64_t(weight)*(-0x1c71c71);
  const auto expected=product>=0?product/65536:-((-product+65535)/65536);
  assert(a.rotationOffset[0]==expected);
  lagi::stepGigralyphBody(a.motion,a.bobPhase,1,{},{},[](unsigned){return 0;});
  lagi::stepGigralyphRotation(a.rotation,a.rotationVelocity,{},a.rotationOffset);
  assert(a.motion.local[0]==0&&a.motion.world[0]==0&&a.motion.anchor[0]==0&&a.motion.velocity[0]==0);
 };
 events.clear();a.complete=true;checkedMorph();assert(a.formTimers[0]==1&&events.size()==5);
 events.clear();unsigned morphFrames=1;while(a.command13.phase==1){checkedMorph();assert(++morphFrames<=101);}
 assert(morphFrames==101&&a.morphWeight==0&&a.rotationOffset[0]==0&&a.battleMotion==101&&events.empty());
 assert(engine.m1AC_battleAutoScrollDeltaBackup[2].asS32()>0&&engine.m1A0_battleAutoScrollDelta[2].asS32()==0);
 for(unsigned i=0;i<11;++i)assert(a.stepFirstFormTransition(engine));assert(!meterCount&&!a.hotpointChanges&&a.models[1].interpolations==11);
 assert(a.stepFirstFormTransition(engine));assert(!a.mainDamageMeterRetired&&!a.auxDamageMeterRetired);assert(a.command13.phase==3&&a.modelForm==2&&a.morphWeight==0x10000&&meterCount==2&&a.models[1].interpolations==12);
 assert((events==std::vector<std::string>{"hotpoints","retire:24","meter:25","meter:26","safe","danger","restore"}));
 assert(a.stepFirstFormTransition(engine));assert(!a.command&&engine.m188_flags.m2_needToSortEnemiesByDistanceFromDragon);
}
