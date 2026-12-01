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
struct Engine{sVec3_FP m1A0_battleAutoScrollDelta;};struct Dragon{sVec3_FP m8_position;sBattleTargetable m8C;u32 m1C0_statusModifiers{};};
struct Grid{sVec3_FP m28,m84_cameraRotationDelta;};
struct Overlay{Engine* m4_battleEngine;Dragon* m18_dragon;Grid* m8_gridTask;};struct Manager{Overlay* m10_battleOverlay;}manager;static auto* gBattleManager=&manager;
struct Shared{bool fault{};};struct LagiGigralyphLargeActor:s_workAreaCopy{Shared data;Shared* shared=&data;u8 completedProjectiles{};};
struct Data{u32 getSaturnPtr(u32 a){return a;}}data;static auto* g_BTL_A5_2=&data;
struct Resource{npcFileDeleter* mC_fileBundle{};};static std::array<Resource,9> dramAllocatorEnd;
struct{int m28[1]{};}cameraProperties2;
static std::vector<lagi::GigraParticleSeed> particles;
static bool spawnGigraParticle(void*,const lagi::GigraParticleSeed& p){particles.push_back(p);return true;}
static u32 rngCalls{};static u32 rngValue=1;static u32 randomNumber(){++rngCalls;return rngValue;}
static u32 performModulo2(u32 n,u32 r){assert(n);return r%n;}
static u16 readSaturnU16(u32){return 1;}
static unsigned steps{},inits{},hits{},sounds{},collisions{};static bool collide{};
static void stepAnimation(s_3dModel*){++steps;}

static void playSystemSoundEffect(int s){assert(s==0x6a);++sounds;}

static void applyDamageToDragon(sBattleTargetable&,u32 damage,sVec3_FP&,int kind,const sVec3_FP&,int tail){assert(damage==49&&!tail&&kind==3);++hits;}




static void pushCurrentMatrix(){}static void popMatrix(){}static void translateCurrentMatrix(const sVec3_FP&){}
static void rotateCurrentMatrixYXZ(const sVec3_FP&){}

static void transformAndAddVecByCurrentMatrix(const sVec3_FP* a,sVec3_FP* b){*b=*a;}

static bool lagiBattleViewContactPoint(const sVec3_FP&,s32 radius,const sVec3_FP&,s32,sVec3_FP&){assert(radius==0x14000);++collisions;return collide;}
template<class T>T* createSubTaskWithCopy(s_workAreaCopy*){return nullptr;}
namespace lagi::tasks{template<class T,class F>void register_work_area_disposer(T*,F){}}
static bool init3DModelRawData(void*,s_3dModel*,int,Bundle*,u16,Animation*,Pose*,void*,sHotpointBundle*){return true;}
static s32 distanceValue{};
static FP dot3_FP(const sVec3_FP*,const sVec3_FP*){return 0;}
static FP sqrt_F(FP){return distanceValue;}
#include "../src/integration/lagi_gigralyph_falling_object.inc"
int main(int argc,char** argv){
 assert(argc==2);std::ifstream file(argv[1],std::ios::binary);
 const std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)),{});
 auto word=[&](u32 a){const auto n=a-0x06054000;return u32(bytes.at(n))*256+bytes.at(n+1);};
 auto lng=[&](u32 a){return word(a)*65536+word(a+2);};
 assert(lng(0x060b07cc)==0x060580ec&&lng(0x060b07d0)==0x06058474);
 assert(word(0x060afe7c)==0x150&&word(0x060afe7e)==0x6d0);
 assert(word(0x060afe88)==0x154&&word(0x060afe8a)==0x6d4&&word(0x060afe8c)==0x8a0);
 Engine engine;Dragon dragon;Grid grid;Overlay overlay{&engine,&dragon,&grid};manager.m10_battleOverlay=&overlay;
 LagiGigralyphLargeActor actor;Animation animation;LagiGigralyphFallingObject p;p.actor=&actor;
 p.models[1].m30_pCurrentAnimation=&animation;p.position[1]=0xd000;p.velocity[1]=-0x4000;p.acceleration[1]=-176;
 assert(p.step()&&!p.phase&&!p.impacted&&!p.hitDone&&!rngCalls);
 assert(p.position[1].v==0x8f50&&p.velocity[1].v==-0x40b0);
 assert(p.step()&&p.phase==1&&p.impacted&&p.hitDone&&p.position[1].v==-0x40b0);
 assert(p.velocity[1].v==0&&p.acceleration[1].v==0&&sounds==1&&rngCalls==3);
 assert(grid.m28[1].v==0x1000&&grid.m84_cameraRotationDelta[0].v==-0x16c16c);
 assert(particles.size()==1&&particles[0].type==10&&particles[0].position[1]==0);
 p.models[1].m16_previousAnimationFrame=1;
 assert(p.step()&&p.phase==2&&p.timer==0&&p.velocity[1].v==-0x555&&steps==1);
 p.timer=150;assert(p.step()&&!p.getTask()->done&&p.timer==151);
 const auto before=p.position[1].v;const auto count=particles.size();
 assert(p.step()&&p.getTask()->done&&p.position[1].v==before-0x555&&particles.size()==count+1);
 // Airborne overlap damages only once; the object keeps falling.
 LagiGigralyphFallingObject hit;hit.actor=&actor;hit.position[1]=0x64000;collide=true;
 assert(hit.step()&&hit.hitDone&&hits==1&&!hit.phase);
 assert(hit.step()&&hits==1&&!hit.phase);
 // Distance retirement still runs final position integration and dust.
 LagiGigralyphFallingObject far;far.actor=&actor;far.phase=2;far.hitDone=true;far.velocity[1]=-0x555;distanceValue=0x200000;
 assert(far.step()&&far.getTask()->done&&far.position[1].v==-0x555);
}
