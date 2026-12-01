#include "lagi/garil_gigralyph_commands.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
using u32=std::uint32_t;using s32=std::int32_t;using s16=std::int16_t;
struct FP{s32 value{};FP()=default;FP(s32 v):value(v){}s32 asS32()const{return value;}FP& operator=(s32 v){value=v;return *this;}};
struct V:std::array<FP,3>{V()=default;V(std::initializer_list<s32> values){unsigned i=0;for(auto v:values)(*this)[i++]=v;}void zeroize(){for(auto& v:*this)v=0;}};
using sVec3_FP=V;
static V writeGigralyphVector(const lagi::GigralyphVec& v){return {v[0],v[1],v[2]};}
static std::vector<unsigned char> prg;
struct File{u32 getSaturnPtr(u32 a){return a;}}file;static auto* g_BTL_A5_2=&file;
static u32 readSaturnU16(u32 a){auto i=a-0x6054000;return u32(prg.at(i))*256+prg.at(i+1);}
struct Grid{V m84_cameraRotationDelta{};};struct Overlay{Grid* m8_gridTask{};};struct Manager{Overlay* m10_battleOverlay{};}manager;static auto* gBattleManager=&manager;
struct s_battleEngine{struct{bool m2000{};}m188_flags;V m418{},m424{},mC_battleCenter{1,2,3};};
struct Model{unsigned id{},steps{};};static void stepAnimation(Model* m){++m->steps;}
static unsigned sound{},text{},rng{},begin{},preset{},binds{},resets{},cameras{};
static std::vector<u32> keys;
static void playSystemSoundEffect(int id){assert(id==0x73);++sound;}
static void battleEngine_displayAttackName(int index,int d,int p){assert(index==14&&d==30&&!p);++text;}
static u32 randomNumber(){++rng;return rng==1?0:rng==2?0xffffff:0x123456;}
static u32 performModulo2(u32 n,u32 r){assert(n==0x16c16c);return r%n;}
static void battleEngine_enableAttackCamera(){++begin;}
static void sEnemyAttackCamera_updateSub0(int p){assert(p==1);++preset;}
static void battleEngine_setDesiredCameraPositionPointer(V*){++binds;}
static void battleEngine_setCurrentCameraPositionPointer(V*){++binds;}
static void battleEngine_resetCameraInterpolation(){++resets;}
static void battleEngineSub1_UpdateSub2(V*,const V& center,const V&,const V&){assert(center[0].asS32()==1&&center[1].asS32()==2&&center[2].asS32()==3);++cameras;}
struct Shared{unsigned signal{},route{};};
struct Actor{
 Shared* shared{};lagi::GigralyphCommand13 command13{};std::array<s16,4> formTimers{};
 std::array<Model,5> models{{{0},{1},{2},{3},{4}}};V cameraEyeRotation{},cameraTargetRotation{},cameraEyeVelocity{},cameraTargetVelocity{};
 unsigned command=6;bool playDamageAnimation(unsigned index,u32 key,bool advance){assert(index>=1&&index<=3&&!advance);keys.push_back(key);return true;}
 void resetCameraReferences(Grid&){}
 void finishCommand(){command=0;command13.phase=0;formTimers[0]=0;}
 #include "../src/integration/lagi_gigralyph_command6.inc"
};
int main(int argc,char** argv){
 assert(argc==2);std::ifstream f(argv[1],std::ios::binary);prg.assign(std::istreambuf_iterator<char>(f),{});
 Grid grid;Overlay overlay{&grid};manager.m10_battleOverlay=&overlay;Shared shared;Actor a;a.shared=&shared;s_battleEngine engine;
 assert(a.stepCommand6(engine)&&!begin);engine.m188_flags.m2000=true;assert(a.stepCommand6(engine));
 assert(shared.signal==6&&a.command13.phase==1&&begin==1&&preset==1&&binds==2&&resets==1&&cameras==2);
 assert(a.models[0].steps==1&&a.models[1].steps==1&&!a.models[4].steps);
 for(unsigned i=0;i<85;++i)assert(a.stepCommand6(engine));assert(a.command13.phase==1&&!shared.route);
 assert(a.stepCommand6(engine));assert(a.command13.phase==2&&shared.route==2);
 for(unsigned i=0;i<86;++i)assert(a.stepCommand6(engine));assert(a.command13.phase==3&&keys.size()==6);
 for(unsigned i=0;i<64;++i)assert(a.stepCommand6(engine));assert(shared.signal==6&&!sound&&!rng);
 grid.m84_cameraRotationDelta[0]=-0x160000;assert(a.stepCommand6(engine));
 assert(shared.signal==5&&sound==1&&text==1&&rng==3&&grid.m84_cameraRotationDelta[0].asS32()==-0x16c16c);
 for(unsigned i=0;i<21;++i)assert(a.stepCommand6(engine));assert(a.command13.phase==4&&keys.size()==9);
 for(unsigned i=0;i<90;++i)assert(a.stepCommand6(engine));assert(a.command13.phase==6&&a.command==6);
 const auto eye=a.cameraEyeRotation[0].asS32();assert(a.stepCommand6(engine));assert(!a.command&&!a.command13.phase&&eye==a.cameraEyeRotation[0].asS32());
 assert(a.models[0].steps==173&&a.models[1].steps==349&&!a.models[4].steps&&cameras==700&&resets==1);
 for(unsigned stage=0;stage<3;++stage)for(unsigned g=0;g<3;++g)assert(keys[3*stage+g]==readSaturnU16(0x60afeb8+stage*8+g*2));
}
