#include "lagi/garil_gigralyph_ambient.h"
#include "lagi/garil_gigralyph_commands.h"
#include <cassert>
#include <vector>
#include <fstream>
#include <iterator>
using u8=std::uint8_t;using u16=std::uint16_t;using u32=std::uint32_t;using s32=std::int32_t;using s16=std::int16_t;
struct FP{s32 v{};FP()=default;FP(s32 a):v(a){}s32 asS32()const{return v;}s32 getInteger()const{return v>>16;}FP& operator=(s32 a){v=a;return *this;}operator s32()const{return v;}};
struct sVec3_FP:std::array<FP,3>{sVec3_FP()=default;sVec3_FP(s32 x,s32 y,s32 z){(*this)[0]=x;(*this)[1]=y;(*this)[2]=z;}void zeroize(){for(auto& x:*this)x=0;}};
static sVec3_FP operator-(const sVec3_FP& a,const sVec3_FP& b){sVec3_FP o;for(unsigned i=0;i<3;++i)o[i]=lagi::formationSubtract(a[i].v,b[i].v);return o;}
using sVec2_FP=std::array<FP,2>;
struct Animation{unsigned m2_numBones=1,m4_numFrames=2;};
struct Hierarchy{unsigned countNumberOfBones(){return 1;}};
struct Pose{std::vector<int> m0_bones{1};};
struct sHotpointBundle{sHotpointBundle(u32){}void* getData(unsigned){return this;}};
struct Bundle{Hierarchy h;Pose p;Animation a;Hierarchy* getModelHierarchy(u16){return &h;}Pose* getStaticPose(u16,unsigned){return &p;}Animation* getAnimation(u32){return &a;}};
struct Alloc{};struct npcFileDeleter{Bundle* m0_fileBundle{};Alloc* m4_vd1Allocation{};};
struct s_workAreaCopy{Bundle* m0_fileBundle{};Alloc* m4_vd1Allocation{};};
struct Task{bool done{};void markFinished(){done=true;}};
template<class T>struct s_workAreaTemplateWithCopy:s_workAreaCopy{struct TypedTaskDefinition{void* init;void(*update)(T*);void(*draw)(T*);void* del;};Task task;Task* getTask(){return &task;}};
struct s_3dModel{struct Point{};std::vector<sHotpointBundle> m_hotpointBundles;std::vector<std::vector<sVec3_FP>> m44_hotpointData;unsigned m12_numBones=1;Animation* m30_pCurrentAnimation{};s16 m16_previousAnimationFrame{};void(*m18_drawFunction)(s_3dModel*){};};
static lagi::GigralyphVec readGigralyphVector(const sVec3_FP& v){return {v[0].v,v[1].v,v[2].v};}
struct sBattleTargetable{sVec3_FP m40;s32 m4C{};bool retired{};};
struct Engine{sVec3_FP m1A0_battleAutoScrollDelta;};struct Dragon{sVec3_FP m8_position;u32 m1C0_statusModifiers{};};
struct Overlay{Engine* m4_battleEngine;Dragon* m18_dragon;};struct Manager{Overlay* m10_battleOverlay;}manager;static auto* gBattleManager=&manager;
struct Shared{bool fault{};};struct LagiGigralyphLargeActor:s_workAreaCopy{Shared data;Shared* shared=&data;u8 completedProjectiles{};};
struct Data{u32 getSaturnPtr(u32 a){return a;}}data;static auto* g_BTL_A5_2=&data;
struct Resource{npcFileDeleter* mC_fileBundle{};};static std::array<Resource,9> dramAllocatorEnd;
struct{int m28[1]{};}cameraProperties2;
static std::vector<lagi::GigraParticleSeed> particles;
static bool spawnGigraParticle(void*,const lagi::GigraParticleSeed& p){particles.push_back(p);return true;}
static u32 rngCalls{};static u32 rngValue=1;static u32 randomNumber(){++rngCalls;return rngValue;}
static u32 performModulo2(u32 n,u32 r){assert(n);return r%n;}
static u16 readSaturnU16(u32){return 1;}static u32 readSaturnU32(u32){return 1;}
static unsigned steps{},inits{},hits{},sounds{},collisions{};static bool collide{};
static void stepAnimation(s_3dModel*){++steps;}
static void initAnimation(s_3dModel* m,Animation* a){m->m30_pCurrentAnimation=a;++inits;}
static void playSystemSoundEffect(int s){assert(s==0x6c);++sounds;}
static void deleteTargetable(sBattleTargetable* t){t->retired=true;}
static void applyDamageToDragon(sBattleTargetable&,u32 damage,sVec3_FP&,int kind,const sVec3_FP&,int tail){assert(damage==12&&!tail&&(kind==1||kind==2));++hits;}
static void computeLookAt(const sVec3_FP&,sVec2_FP& a){a={FP(0),FP(0)};}
static FP getSin(s32){return 0;}static FP getCos(s32){return 0x10000;}
static FP MTH_Mul(s32 a,s32 b){return lagi::formationMultiply(a,b);}
static FP MTH_Mul_5_6(s32 a,s32 b,s32 c){return lagi::formationMultiply(a,lagi::formationMultiply(b,c));}
static void pushCurrentMatrix(){}static void popMatrix(){}static void translateCurrentMatrix(const sVec3_FP&){}
static void rotateCurrentMatrixYXZ(const sVec3_FP&){}static void rotateCurrentMatrixY(s32){}
static void scaleCurrentMatrixRow0(s32){}static void scaleCurrentMatrixRow1(s32){}static void scaleCurrentMatrixRow2(s32){}
static void transformAndAddVecByCurrentMatrix(const sVec3_FP* a,sVec3_FP* b){*b=*a;}
static void transformAndAddVec(const sVec3_FP& a,sVec3_FP& b,int){b=a;}
static bool lagiBattleViewContactPoint(const sVec3_FP&,s32 radius,const sVec3_FP&,s32,sVec3_FP&){assert(radius==0x4000);++collisions;return collide;}
template<class T>T* createSubTaskWithCopy(s_workAreaCopy*){return nullptr;}
namespace lagi::tasks{template<class T,class F>void register_work_area_disposer(T*,F){}}
static bool init3DModelRawData(void*,s_3dModel*,int,Bundle*,u16,Animation*,Pose*,void*,sHotpointBundle*){return true;}
#include "../src/integration/lagi_gigralyph_projectile.inc"
int main(int argc,char** argv){
 assert(argc==2);std::ifstream file(argv[1],std::ios::binary);
 const std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)),{});
 auto word=[&](u32 a){const auto n=a-0x06054000;return u32(bytes.at(n))*256+bytes.at(n+1);};
 auto lng=[&](u32 a){return word(a)*65536+word(a+2);};
 assert(lng(0x060b079c)==0x0605652e&&lng(0x060b07a0)==0x06056fa0);
 assert(word(0x060afe64)==0x14c&&word(0x060afe66)==0x6cc);
 assert(word(0x060afe70)==0x148&&word(0x060afe72)==0x6c8);
 assert(word(0x060afee0)==0x898&&word(0x060afee2)==0x89c);
 assert(word(0x060566da)==0x1999&&word(0x0605699e)==0x4000);
 assert(lng(0x06056484)==0x71c71c&&lng(0x0605648c)==0xe38e38);

 Engine engine;Dragon dragon;Overlay overlay{&engine,&dragon};manager.m10_battleOverlay=&overlay;
 LagiGigralyphLargeActor actor;sBattleTargetable target;sVec3_FP source;Bundle bundle;Animation animation;
 LagiGigralyphProjectile p;p.actor=&actor;p.source=&source;p.target=&target;p.dragonPosition=&dragon.m8_position;p.m0_fileBundle=&bundle;p.kind=1;
 p.model.m30_pCurrentAnimation=&animation;
 for(unsigned i=0;i<10;++i){assert(p.step());assert(p.phase==0);}
 assert(p.step()&&p.phase==1&&p.scale==0x10000&&inits==1&&steps==11);
 p.model.m16_previousAnimationFrame=1;
 assert(p.step()&&p.phase==2&&p.timer==64&&sounds==1&&steps==11);
 assert(p.velocity[2].v==0x4000);
 for(unsigned i=0;i<65;++i){assert(p.step());assert(p.phase==2);}
 assert(p.step()&&p.phase==5&&actor.completedProjectiles==1&&target.retired&&!hits);
 const auto before=rngCalls;assert(p.step()&&p.getTask()->done&&particles.size()==5&&rngCalls==before+15);
 // A guarded dragon bounces the model and integrates a second time on hit.
 LagiGigralyphProjectile bounce;bounce.actor=&actor;bounce.source=&source;bounce.target=&target;bounce.dragonPosition=&dragon.m8_position;
 bounce.phase=2;bounce.timer=64;bounce.velocity={1000,2000,3000};
 dragon.m1C0_statusModifiers=0x400;collide=true;const auto count=actor.completedProjectiles;
 assert(bounce.step()&&bounce.phase==4&&bounce.timer==30&&hits==1&&actor.completedProjectiles==count+1);
 assert(bounce.position[0].v==900&&bounce.position[1].v==5720&&bounce.position[2].v==2700);
 assert(bounce.acceleration[1].v==-176&&rngCalls==before+19);
 // Smoke uses drawn view-space model hotpoints, not actor origin.
 particles.clear();bounce.model.m44_hotpointData={{{111,222,333}}};
 assert(bounce.smoke()&&particles.size()==1&&(particles[0].position==lagi::GigralyphVec{111,222,333}));
}
