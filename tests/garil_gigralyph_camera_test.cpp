#include "lagi/garil_gigralyph_commands.h"
#include "lagi/garil_gigralyph_ambient.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
using u32=std::uint32_t;using s32=std::int32_t;using s16=std::int16_t;
struct sVec3_FP:lagi::GigralyphVec{void zeroize(){fill(0);}};
static sVec3_FP writeGigralyphVector(const lagi::GigralyphVec& v){return {v};}
static lagi::GigralyphVec readGigralyphVector(const sVec3_FP& v){return v;}
struct s_battleGrid {sVec3_FP mE4_currentCameraReferenceCenter{},mF0_currentCameraReferenceForward{},m108_deltaCameraPosition{},m114_deltaCameraTarget{},m134_desiredCameraPosition{},m140_desiredCameraTarget{};};
struct s_battleEngine {struct{bool m2000{},m800{};}m188_flags;sVec3_FP m418{},m424{};sVec3_FP* eye{};sVec3_FP* target{};};
struct Dragon{sVec3_FP m8_position{};};
struct Overlay{s_battleGrid* m8_gridTask{};Dragon* m18_dragon{};};
struct Manager{Overlay* m10_battleOverlay{};} manager;
static Manager* gBattleManager=&manager;
static s_battleEngine* currentEngine;
static std::vector<int> sounds;
static unsigned presets{},interpolations{},restores{},midpoints{},spawns{},transforms{};
static void playSystemSoundEffect(int id){sounds.push_back(id);}
static void battleEngine_enableAttackCamera(){currentEngine->m188_flags.m800=true;}
static void sEnemyAttackCamera_updateSub0(int p){assert(p==1);++presets;auto& g=*manager.m10_battleOverlay->m8_gridTask;g.m134_desiredCameraPosition={{10,20,30}};g.m140_desiredCameraTarget={{40,50,60}};}
static void battleEngine_setDesiredCameraPositionPointer(sVec3_FP* p){assert(p==&currentEngine->m424);currentEngine->target=p;}
static void battleEngine_setCurrentCameraPositionPointer(sVec3_FP* p){assert(p==&currentEngine->m418);currentEngine->eye=p;}
static void battleEngine_resetCameraInterpolation(){++interpolations;}
static void battleEngine_restoreCameraDefault(){++restores;currentEngine->m188_flags.m800=false;}
static void battleEngine_resetBattleCameraPreset(){auto& g=*manager.m10_battleOverlay->m8_gridTask;g.m134_desiredCameraPosition={{1,2,3}};g.m140_desiredCameraTarget={{4,5,6}};}
static void displayFormationName(int a,int b,int c){assert(a==1&&b==1&&c==11);++midpoints;}
static void battleEngineSub1_UpdateSub2(sVec3_FP* out,const sVec3_FP& base,const sVec3_FP& offset,const sVec3_FP& rotation){assert((rotation==lagi::GigralyphVec{}));for(unsigned i=0;i<3;++i)(*out)[i]=lagi::formationAdd(base[i],offset[i]);++transforms;}
static u32 randomNumber(){return 0;}
static u32 performModulo2(u32 n,u32 r){assert(n);return r%n;}
static bool spawnGigraParticle(void*,const lagi::GigraParticleSeed& seed){assert(seed.type==11);++spawns;return true;}
struct Shared{std::uint8_t command=13;};
struct Target{sVec3_FP m10_position{};};
struct Group{unsigned registered=1;std::array<Target,1> records{};};
struct LagiGigralyphLargeActor {
 Shared* shared{};sVec3_FP meterAnchor{{10,0,20}};
 sVec3_FP cameraEyeRotation{},cameraTargetRotation{},cameraEyeVelocity{},cameraTargetVelocity{};
 std::array<Group,4> groups{};std::array<s16,4> formTimers{};
 lagi::GigralyphCommand13 command13{};lagi::GigralyphInitialMotion motion{};
 #include "../src/integration/lagi_gigralyph_command13.inc"
};
int main(int argc,char** argv){
 assert(argc==3);auto load=[](const char* p){std::ifstream f(p,std::ios::binary);return std::vector<unsigned char>((std::istreambuf_iterator<char>(f)),{});};const auto a=load(argv[1]),b=load(argv[2]);
 assert(std::equal(a.begin()+0x60b4a98-0x6054000,a.begin()+0x60b4a98-0x6054000+108,b.begin()+0x60ac478-0x6054000));
 Shared shared;LagiGigralyphLargeActor actor;actor.shared=&shared;
 s_battleEngine engine;currentEngine=&engine;s_battleGrid grid;Dragon dragon;dragon.m8_position={{100,200,300}};Overlay overlay{&grid,&dragon};manager.m10_battleOverlay=&overlay;
 assert(actor.stepCommand13(engine)&&!presets&&!transforms);
 engine.m188_flags.m2000=true;assert(actor.stepCommand13(engine));
 assert(presets==1&&interpolations==1&&engine.m188_flags.m800);
 assert((engine.m418==lagi::GigralyphVec{100,200,300-0x200000}));
 assert((engine.m424==lagi::GigralyphVec{10,0,20-0xa000}));
 assert(engine.eye==&engine.m418&&engine.target==&engine.m424);
 assert(grid.mE4_currentCameraReferenceCenter==grid.m134_desiredCameraPosition);
 assert(grid.mF0_currentCameraReferenceForward==grid.m140_desiredCameraTarget);
 const auto oldCurrent=actor.motion.local;
 for(unsigned i=0;i<181;++i)assert(actor.stepCommand13(engine));
 assert(actor.motion.desired[2]==0&&actor.motion.local==oldCurrent&&midpoints==1);
 for(unsigned i=0;i<61;++i)assert(actor.stepCommand13(engine));
 assert(actor.command13.phase==3&&restores==1&&!engine.m188_flags.m800);
 assert(spawns==242*4&&transforms==243*2);
 assert(grid.mE4_currentCameraReferenceCenter==grid.m134_desiredCameraPosition);
 assert(actor.stepCommand13(engine)&&!shared.command);
}
