#include <array>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <vector>
using s16=std::int16_t;using s32=std::int32_t;
struct FP {s32 v{};s32 asS32()const{return v;}FP& operator=(s32 x){v=x;return *this;}};
using sVec3_FP=std::array<FP,3>;
struct Model {int m16_previousAnimationFrame{};};
struct Target {bool retired{};};
struct Meter {s16* m24{};sVec3_FP* m0{};sVec3_FP m10{};unsigned m31{};};
struct Task {bool finished{};bool isFinished()const{return finished;}} meterTask;
static Meter* linkedMeter{};
namespace lagi {
s32 formationAdd(s32 a,s32 b){return static_cast<s32>(std::uint32_t(a)+std::uint32_t(b));}
namespace tasks {Task* find_linked_work_area_task(const void* area){return area && area==linkedMeter?&meterTask:nullptr;}}
}
struct LagiLathumRig {
    sVec3_FP localPosition{},position{},cameraEye{},cameraTarget{};
    std::array<Model,1> models{};
    struct Group {std::vector<Target> targets;};std::array<Group,9> groups{};
    Meter* lifeMeter{};s16 health{},controllerTimer{};unsigned substate{},modelPhase=1,hideBody{};bool fault{};
};
struct s_battleEngine {struct {bool m2000{},m100_attackAnimationFinished{};} m188_flags;};
static unsigned animations{},sounds{},retirements{},modeCalls{},enables{},restores{};static bool introFinished{};
static sVec3_FP *eye{},*target{};
constexpr int m2=2;
void stepAnimation(Model* m){++animations;++m->m16_previousAnimationFrame;}
void setAnimationFrame(Model* m,int n){m->m16_previousAnimationFrame=n;}
void playSystemSoundEffect(int id){assert(id==0x6e);++sounds;}
void deleteTargetable(Target* p){assert(!p->retired);p->retired=true;++retirements;}
bool battleEngine_isBattleIntroFinished(){return introFinished;}
void battleEngine_SetBattleMode(int n){assert(n==2);++modeCalls;}
void battleEngine_setCurrentCameraPositionPointer(sVec3_FP* p){eye=p;}
void battleEngine_setDesiredCameraPositionPointer(sVec3_FP* p){target=p;}
void battleEngine_enableAttackCamera(){++enables;}
void battleEngine_restoreCameraDefault(){++restores;eye=target=nullptr;}
s16 lagiLathumDamageWord(s32 n){auto bits=std::uint16_t(n);return static_cast<s16>(bits<0x8000u?int(bits):int(bits)-0x10000);}
#include "../src/integration/lagi_lathum_death.inc"
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);
    std::vector<unsigned char> prg((std::istreambuf_iterator<char>(f)),{});
    auto byte=[&](unsigned a){return unsigned(prg.at(a-0x06054000));};
    auto word=[&](unsigned a){return byte(a)*256+byte(a+1);};
    auto lng=[&](unsigned a){return word(a)*65536u+word(a+2);};
    assert(word(0x06055b28)==0x2000 && lng(0x06055b44)==0x64000 && word(0x06055ab2)==0x8821);
    assert(word(0x06055aee)==0x0e34 && word(0x06055afa)==0xe301 && word(0x06055b06)==0xe208);
    assert(word(0x06055c6a)==240 && word(0x06055be6)==0x4211 && word(0x06055c0a)==0xe30f && word(0x06055c20)==0x4215);
    assert(word(0x06055ff0)==0x3b2 && word(0x060560a8)==0x3b2 && word(0x06055fc6)==0xa085);
    unsigned total=0;for(unsigned g=0;g<9;++g)total+=byte(0x060a3efb+g);assert(total==13);
    unsigned coreCount=0;for(unsigned bone=0;bone<21;++bone){auto ea=lng(0x060a3e00+8*bone),n=lng(0x060a3e04+8*bone);for(unsigned p=0;p<n;++p){assert(lng(ea+20*p)==0xf0000001);++coreCount;}}assert(coreCount==11);
    s_battleEngine e;LagiLathumRig r;sVec3_FP dragon{};Meter meter;
    r.position[2]=100;dragon[1]=42;meter.m24=&r.health;meter.m0=&r.position;meter.m31=2;
    r.lifeMeter=linkedMeter=&meter;
    for(unsigned i=0;i<9;++i)r.groups[i].targets.resize(byte(0x060a3efb+i));
    auto tick=[&]{lagiUpdateLathumDeath(r,e,dragon);};
    tick();assert(r.modelPhase==2 && r.substate==1 && !r.lifeMeter && meter.m31==11 && !meter.m0 && meter.m24!=&r.health && *meter.m24==0);
    assert(meter.m10[2].asS32()==100 && retirements==13 && sounds==1 && r.localPosition[2].asS32()==0x2000);
    assert(r.cameraEye[1].asS32()==42 && r.cameraTarget[2].asS32()==100+0x64000);
    tick();assert(r.substate==1 && !modeCalls);introFinished=true;tick();assert(r.substate==2 && modeCalls==1);
    tick();assert(r.substate==2 && !enables);e.m188_flags.m2000=true;tick();assert(r.substate==3 && r.controllerTimer==240 && enables==1 && eye==&r.cameraEye && target==&r.cameraTarget);
    for(unsigned i=0;i<240;++i){tick();assert(r.substate==3 && !r.hideBody && !e.m188_flags.m100_attackAnimationFinished);}
    assert(r.controllerTimer==0);tick();assert(r.substate==10 && r.controllerTimer==-1 && !restores);
    tick();assert(r.substate==11 && r.controllerTimer==15 && restores==1 && e.m188_flags.m100_attackAnimationFinished);
    for(unsigned i=0;i<14;++i){tick();assert(!r.hideBody);}tick();assert(r.hideBody && r.controllerTimer==0);
    assert(retirements==13 && sounds==1 && restores==1 && r.models[0].m16_previousAnimationFrame==33);
    LagiLathumRig broken;broken.lifeMeter=&meter;linkedMeter=nullptr;
    lagiUpdateLathumDeath(broken,e,dragon);assert(broken.fault && broken.modelPhase==1 && broken.substate==0 && retirements==13 && sounds==1);
    linkedMeter=&meter;meterTask.finished=true;broken.fault=false;
    lagiUpdateLathumDeath(broken,e,dragon);assert(broken.fault && broken.modelPhase==1 && broken.substate==0);
}
