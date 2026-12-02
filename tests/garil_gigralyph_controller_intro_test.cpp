#include <array>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <vector>
using u32=std::uint32_t;using s16=std::int16_t;using u8=std::uint8_t;using eBattleModes=int;
namespace lagi{static int formationAdd(int a,int b){return int(unsigned(a)+unsigned(b));}}
struct FP{int value{};int asS32()const{return value;}FP& operator=(int v){value=v;return *this;}};
struct sVec3_FP:std::array<FP,3>{void zeroize(){for(auto& v:*this)v=0;}};
struct Task{bool finished{},deleteCleared{};Task* m4_pSubTask{},*m0_pNextTask{};void* area{};auto* getTask(){return this;}void* getWorkArea(){return area;}void markFinished(){finished=true;}bool isFinished(){return finished;}void clearDeleteMethod(){deleteCleared=true;}};
using s_task=Task;
struct sFormationIntroEffectTask:Task{u8 m3_entryIndex{};}dialogue;
namespace lagi::tasks{template<class T,class F>void register_work_area_disposer(T*,F){}}
struct s_battleGrid{sVec3_FP mE4_currentCameraReferenceCenter,m134_desiredCameraPosition,mF0_currentCameraReferenceForward,m140_desiredCameraTarget,m108_deltaCameraPosition,m114_deltaCameraTarget;};
struct s_battleEngine{Task* m3D0{};sVec3_FP m418,m424;struct{bool m2000{},m100_attackAnimationFinished{};}m188_flags;};
struct Dragon{sVec3_FP m8_position;};struct Overlay{s_battleGrid* m8_gridTask;Dragon* m18_dragon;};struct Manager{Overlay* m10_battleOverlay;}manager;static auto* gBattleManager=&manager;
struct File{u32 getSaturnPtr(u32 a){return a;}}file;static auto* g_BTL_A5_2=&file;
static int restored{},preset{},enabled{},interpolated{},observedMode=-1,names{},created{};static sVec3_FP* eyePointer{},*targetPointer{};static std::vector<const sVec3_FP*> anchors;
static void battleEngine_restoreCameraDefault(){++restored;}static void battleEngine_resetBattleCameraPreset(){++preset;}
static void battleEngine_enableAttackCamera(){++enabled;}static void battleEngine_resetCameraInterpolation(){++interpolated;}
static void battleEngine_SetBattleMode(int m){observedMode=m;}static void battleEngine_setDesiredCameraPositionPointer(sVec3_FP* p){targetPointer=p;}static void battleEngine_setCurrentCameraPositionPointer(sVec3_FP* p){eyePointer=p;}
static void battleEngineSub1_UpdateSub2(sVec3_FP*,const sVec3_FP& anchor,const sVec3_FP&,const sVec3_FP&){anchors.push_back(&anchor);}
static void displayFormationName(int a,int b,int c){assert(a==0&&b==1&&c==11);++names;}
template<class T,class Owner>static T* createSubTaskWithArg(Owner* owner,u32 a){assert(a==0x060aefc8);++created;dialogue.area=&dialogue;owner->getTask()->m4_pSubTask=&dialogue;return &dialogue;}
struct Controller:Task{struct{bool smallRetired{};u8 introPhase{};}shared;struct Small{sVec3_FP meterAnchor;}smallStorage;Small* small=&smallStorage;sVec3_FP introEyeOffset,introEyeVelocity,introEyeRotation,introEyeAngularVelocity,introTargetOffset,introTargetVelocity,introTargetRotation,introTargetAngularVelocity;s16 introTimers[2]{};sFormationIntroEffectTask* introDialogue{};u8 mode{};
#include "../src/integration/lagi_gigralyph_controller_intro.inc"
};
int main(int argc,char** argv){assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<unsigned char> bytes(std::istreambuf_iterator<char>(f),{});auto word=[&](u32 a){return unsigned(bytes.at(a-0x06054000))*256+bytes.at(a+1-0x06054000);};assert(word(0x060558cc)==0xb8&&word(0x06055bc4)==0x88&&word(0x06055d2e)==0x199);
 s_battleGrid grid;Dragon dragon;Overlay overlay{&grid,&dragon};manager.m10_battleOverlay=&overlay;s_battleEngine engine;Task intro;Controller c;
 assert(c.stepControllerIntro(engine)&&!c.shared.introPhase);engine.m3D0=&intro;assert(c.stepControllerIntro(engine));assert(intro.finished&&intro.deleteCleared&&!engine.m3D0&&c.shared.introPhase==1&&observedMode==2&&restored==1&&preset==1&&enabled==1&&interpolated==1&&targetPointer==&engine.m424&&!eyePointer&&anchors.back()==&dragon.m8_position);
 assert(c.introTargetOffset[2].asS32()==-0x32000&&c.introTargetRotation[0].asS32()==0xaaaaaa&&c.introTargetRotation[1].asS32()==0x2000000);
 assert(c.stepControllerIntro(engine)&&c.shared.introPhase==1);assert(c.introTargetRotation[0].asS32()==0xaaaaaa-0x5b05b);
 engine.m188_flags.m2000=true;assert(c.stepControllerIntro(engine)&&c.shared.introPhase==2&&!created);
 engine.m188_flags.m2000=false;assert(c.stepControllerIntro(engine)&&c.shared.introPhase==2&&!created);
 engine.m188_flags.m2000=true;assert(c.stepControllerIntro(engine)&&c.shared.introPhase==3&&created==1&&c.introDialogue==&dialogue);
 assert(c.stepControllerIntro(engine)&&c.shared.introPhase==3);dialogue.m3_entryIndex=1;assert(c.stepControllerIntro(engine)&&c.shared.introPhase==5&&eyePointer==&engine.m418&&targetPointer==&engine.m424&&interpolated==2&&c.introEyeOffset[2].asS32()==0x14000&&c.introEyeRotation[1].asS32()==0x71c71c7&&anchors.back()==&c.small->meterAnchor);
 c.introEyeRotation[0]=-0x2000000;c.introEyeOffset[2]=0x3bfff;assert(c.stepControllerIntro(engine));assert(!c.introEyeAngularVelocity[0].asS32()&&c.introEyeOffset[2].asS32()==0x3c198&&c.shared.introPhase==5&&restored==1);
 dialogue.finished=true;assert(c.stepControllerIntro(engine)&&c.shared.introPhase==6&&!c.introDialogue&&restored==2&&engine.m188_flags.m100_attackAnimationFinished);
 assert(c.stepControllerIntro(engine)&&names==1&&c.shared.introPhase==7);assert(c.stepControllerIntro(engine)&&c.mode==1&&!c.shared.introPhase);
 c.shared.smallRetired=true;assert(!c.stepControllerIntro(engine));
 // A stale work-area address must not be dereferenced or treated as success.
 for(unsigned phase:{3u,5u}) {
    Controller broken;broken.shared.introPhase=u8(phase);
    auto* expired=new sFormationIntroEffectTask;broken.introDialogue=expired;delete expired;
    Task unrelated;unrelated.area=&unrelated;broken.m4_pSubTask=&unrelated;
    assert(!broken.stepControllerIntro(engine)&&broken.shared.introPhase==phase&&restored==2);
 }
}
