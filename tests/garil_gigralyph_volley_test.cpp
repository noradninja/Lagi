#include "lagi/garil_gigralyph_ambient.h"
#include "lagi/garil_gigralyph_commands.h"
#include "lagi/garil_gigralyph_volley_motion.h"
#include "lagi/native_battle_target_storage.h"
#include <cassert>
#include <vector>
#include <fstream>
#include <iterator>
#include <set>
using u8=std::uint8_t;using u16=std::uint16_t;using u32=std::uint32_t;using s32=std::int32_t;using s16=std::int16_t;
struct FP{s32 v{};FP()=default;FP(s32 a):v(a){}s32 asS32()const{return v;}s32 getInteger()const{return v>>16;}FP& operator=(s32 a){v=a;return *this;}operator s32()const{return v;}};
struct sVec3_FP:std::array<FP,3>{sVec3_FP()=default;sVec3_FP(s32 x,s32 y,s32 z){(*this)[0]=x;(*this)[1]=y;(*this)[2]=z;}void zeroize(){for(auto& x:*this)x=0;}};
static sVec3_FP operator-(const sVec3_FP& a,const sVec3_FP& b){sVec3_FP o;for(unsigned i=0;i<3;++i)o[i]=lagi::formationSubtract(a[i].v,b[i].v);return o;}
using sVec2_FP=std::array<FP,2>;
struct Animation{unsigned m2_numBones=1,m4_numFrames=2;};
struct Hierarchy{unsigned countNumberOfBones(){return 1;}};
struct Pose{std::vector<int> m0_bones{1};};
struct sHotpointBundle{sHotpointBundle(u32){}void* getData(unsigned){return this;}};
struct Bundle{Hierarchy h;Pose p;Animation a;Hierarchy* getModelHierarchy(u16){return &h;}Pose* getStaticPose(u32,unsigned){return &p;}Animation* getAnimation(u32){return &a;}};
struct Alloc{};struct npcFileDeleter{Bundle* m0_fileBundle{};Alloc* m4_vd1Allocation{};};
struct s_workAreaCopy{Bundle* m0_fileBundle{};Alloc* m4_vd1Allocation{};};
struct Task{bool done{};void markFinished(){done=true;}bool isFinished()const{return done;}};
template<class T>struct s_workAreaTemplateWithCopy:s_workAreaCopy{struct TypedTaskDefinition{void* init;void(*update)(T*);void(*draw)(T*);void* del;};void(*m_DrawMethod)(T*){};Task task;Task* getTask(){return &task;}};
struct s_3dModel{struct Point{};std::vector<sHotpointBundle> m_hotpointBundles;std::vector<std::vector<sVec3_FP>> m44_hotpointData;unsigned m12_numBones=1;u16 mC_modelIndexOffset{};Animation* m30_pCurrentAnimation{};s16 m16_previousAnimationFrame{};void(*m18_drawFunction)(s_3dModel*){};};
static lagi::GigralyphVec readGigralyphVector(const sVec3_FP& v){return {v[0].v,v[1].v,v[2].v};}
static sVec3_FP writeGigralyphVector(const lagi::GigralyphVec& v){return {v[0],v[1],v[2]};}
struct sBattleTargetable{sVec3_FP m40,m10_position;s32 m4C=0x1000;u32 m50_flags{};bool retired{};};
template<std::size_t Count>
using GigralyphBattleTargets=lagi::BattleTargetStorage<sBattleTargetable,sVec3_FP,Count>;
template<std::size_t Count>static GigralyphBattleTargets<Count>* allocateGigralyphBattleTargets(){return nullptr;}
struct Entry{int m0_isActive=-1;sBattleTargetable* m4_targetable{};};
struct Engine{sVec3_FP m1A0_battleAutoScrollDelta;unsigned m22C_dragonCurrentQuadrant{};std::array<Entry,128> m49C_enemies;struct{bool m100_attackAnimationFinished{};}m188_flags;};struct Dragon{sVec3_FP m8_position;sBattleTargetable m8C;u32 m1C0_statusModifiers{};};
struct Overlay{Engine* m4_battleEngine;Dragon* m18_dragon;};struct Manager{Overlay* m10_battleOverlay;}manager;static auto* gBattleManager=&manager;
struct Shared{bool fault{};unsigned form=1,fd=1;s_workAreaCopy* controller{};};struct LagiGigralyphLargeActor:s_workAreaCopy{struct Group{unsigned registered=1;std::array<sBattleTargetable,1> records;};std::array<Group,4> groups;Shared data;Shared* shared=&data;u8 completedProjectiles{};};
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

static void playSystemSoundEffect(int s){assert(s==0x67);++sounds;}
static void deleteTargetable(sBattleTargetable* t){t->retired=true;t->m50_flags|=0x40000;}
static void applyDamageToDragon(sBattleTargetable&,u32 damage,sVec3_FP&,int kind,const sVec3_FP&,int tail){assert((damage==10||damage==3)&&!tail&&kind==1);++hits;}
static void computeLookAt(const sVec3_FP&,sVec2_FP& a){a={FP(0),FP(0)};}



static void pushCurrentMatrix(){}static void popMatrix(){}static void translateCurrentMatrix(const sVec3_FP&){}
static void rotateCurrentMatrixYXZ(const sVec3_FP&){}static void rotateCurrentMatrixY(s32){}
static void scaleCurrentMatrixRow0(s32){}static void scaleCurrentMatrixRow1(s32){}static void scaleCurrentMatrixRow2(s32){}
static void transformAndAddVecByCurrentMatrix(const sVec3_FP* a,sVec3_FP* b){*b=*a;}
static void transformAndAddVec(const sVec3_FP& a,sVec3_FP& b,int){b=a;}
static bool lagiBattleViewContactPoint(const sVec3_FP&,s32 radius,const sVec3_FP&,s32,sVec3_FP&){assert(radius==0x1000);++collisions;return collide;}
template<class T>T* createSubTaskWithCopy(s_workAreaCopy*){return nullptr;}
static s_workAreaCopy* siblingAnchor{};
template<class T>T* createSiblingTaskWithCopy(s_workAreaCopy* owner){siblingAnchor=owner;return nullptr;}
namespace lagi::tasks{template<class T,class F>void register_work_area_disposer(T*,F){}}
static bool init3DModelRawData(void*,s_3dModel*,int,Bundle*,u16,Animation*,Pose*,void*,sHotpointBundle*){return true;}
static bool playerTurn{};static unsigned battleMode{},attackMask{},safety{};
enum class eBattleModes{m7=7};
static bool battleEngine_isPlayerTurnActive(){return playerTurn;}
static void battleEngine_SetBattleMode(eBattleModes n){battleMode=unsigned(n);}
static void battleEngine_FlagQuadrantBitForAttack(unsigned n){attackMask=n;}
static void battleEngine_FlagQuadrantBitForSafety(unsigned n){assert(!n);++safety;}
static sVec3_FP* getBattleTargetablePosition(sBattleTargetable& t){return &t.m10_position;}
static void initTargetable(sBattleTargetable*,void*,sVec3_FP*,int,unsigned,int,int,int){}
#include "../src/integration/lagi_gigralyph_volley_projectile.inc"
#include "../src/integration/lagi_gigralyph_volley.inc"
int main(int argc,char** argv){
 assert(argc==3);
 auto load=[](const char* path){std::ifstream f(path,std::ios::binary);return std::vector<unsigned char>((std::istreambuf_iterator<char>(f)),{});};
 const auto prg=load(argv[1]),mcb=load(argv[2]);assert(prg.size()==419380&&mcb.size()==347868);
 auto word=[&](u32 a){const auto i=a-0x06054000;return u32(prg.at(i))*256+prg.at(i+1);};
 auto lng=[&](u32 a){return word(a)*65536+word(a+2);};
 auto ml=[&](u32 a){return (u32(mcb.at(a))<<24)|(u32(mcb.at(a+1))<<16)|(u32(mcb.at(a+2))<<8)|mcb.at(a+3);};
 auto nodes=[&](auto&& self,u32 a,std::set<u32>& seen)->unsigned {
  if(!a)return 0;
  assert(a+12<=mcb.size()&&seen.insert(a).second&&ml(a)<mcb.size());
  return 1+self(self,ml(a+4),seen)+self(self,ml(a+8),seen);
 };
 unsigned bones=0;
 for(unsigned i=0;i<20;++i) {
  std::set<u32> seen;const auto count=nodes(nodes,ml(word(0x060afd54+2*i)),seen);
  if(!i)bones=count;
  assert(count==bones&&bones>0&&ml(lng(0x060afd7c+4*i))+bones*36<=mcb.size());
 }
 assert(lng(0x060b07ac)==0x060571bc&&lng(0x060b07bc)==0x06057618&&lng(0x060b07c0)==0x06057e24);
 assert(word(0x060577cc)==0x51e&&word(0x060575e6)==0x1000&&lng(0x06057610)==0xf0000000);

 using V=lagi::GigralyphVec;
 assert(lagi::gigralyphArithmeticShift(-3,1)==-2&&lagi::gigralyphArithmeticShift(-3,0xffffffff)==-1);
 assert(!lagi::gigralyphArithmeticShift(3,0xffffffff));
 V acceleration{7,8,9};lagi::retargetGigralyphVolley(127,V{10000,-10000,0},V{},V{16,-16,0},acceleration);
 assert((acceleration==V{7,8,9}));
 lagi::retargetGigralyphVolley(64,V{10000,-10000,0},V{},V{16,-16,0},acceleration);
 assert((acceleration==V{4,-4,0}));
 lagi::retargetGigralyphVolley(1,V{10000,-10000,0},V{},V{16,-16,0},acceleration);
 assert((acceleration==V{0,0,0}));
 Engine engine;Dragon dragon;Overlay overlay{&engine,&dragon};manager.m10_battleOverlay=&overlay;
 LagiGigralyphLargeActor actor;sVec3_FP source;dragon.m8C.m10_position={0x40000,0,0};dragon.m8_position={0x80000,0,0};s16 completed=0;
 std::array<GigralyphBattleTargets<1>,3> storage{};unsigned storageIndex=0;
 auto init=[&](LagiGigralyphVolleyProjectile& p){auto& backing=storage.at(storageIndex++);p.target=backing.records.data();p.targetPosition=backing.positions.data();p.actor=&actor;p.completed=&completed;p.source=&source;p.dragonTarget=&dragon.m8C;p.dragonPosition=&dragon.m8C.m10_position;p.registered=true;};
 LagiGigralyphVolleyProjectile p;init(p);p.offset={1000,0,0};
 for(unsigned i=0;i<51;++i){assert(p.step());assert(p.phase==0);}
 assert(p.spread>0x10000);assert(p.step()&&p.phase==1&&p.spread==0x10000&&p.timer==240&&p.meshFrame==3);
 assert(p.step()&&p.phase==1&&p.position[0].v==1000);
 p.flags=0x8000000;assert(p.step()&&p.phase==2&&p.timer==128&&p.velocity[0].v==0);
 assert(p.step()&&p.phase==2&&p.timer==127);
 LagiGigralyphVolleyProjectile killed;init(killed);killed.phase=1;killed.target->m50_flags=0x80000;
 assert(killed.step()&&killed.phase==3&&killed.target->retired&&!(killed.target->m50_flags&0x80000));
 const auto draws=rngCalls;assert(killed.step()&&killed.phase==4&&completed==1&&particles.size()==10&&rngCalls==draws+30);
 assert(killed.step()&&killed.getTask()->done);
 LagiGigralyphVolleyProjectile* handle=&killed;killed.handle=&handle;LagiGigralyphVolleyProjectile::Delete(&killed);assert(!handle && storage[1].records[0].retired && killed.target==storage[1].records.data());
 LagiGigralyphVolleyProjectile attached;init(attached);attached.phase=2;attached.timer=100;collide=true;
 assert(attached.step()&&attached.phase==5&&hits==1&&attached.position[0].v==0x80000);
 attached.timer=-1;assert(attached.step()&&attached.phase==3&&hits==2&&attached.position[0].v==0x80000);
 s_workAreaCopy controller;Bundle bundle;Alloc alloc;actor.shared->controller=&controller;actor.m0_fileBundle=&bundle;actor.m4_vd1Allocation=&alloc;
 const auto beforeFailedAllocation=rngCalls;
 assert(spawnGigralyphVolley(&actor,1)&&siblingAnchor==&actor&&rngCalls==beforeFailedAllocation);
 LagiGigralyphVolley monitor;monitor.actor=&actor;monitor.shots[0]=&p;
 LagiGigralyphVolley::Update(&monitor);assert(monitor.phase==1);
 playerTurn=true;LagiGigralyphVolley::Update(&monitor);assert(monitor.timeout==180);
 playerTurn=false;for(unsigned i=0;i<180;++i)LagiGigralyphVolley::Update(&monitor);
 assert(monitor.phase==1);LagiGigralyphVolley::Update(&monitor);assert(monitor.phase==3&&battleMode==7&&(p.flags&0x8000000));
 monitor.completed=4;LagiGigralyphVolley::Update(&monitor);assert(monitor.phase==6&&engine.m188_flags.m100_attackAnimationFinished&&attackMask==15);
 for(unsigned i=0;i<31;++i){LagiGigralyphVolley::Update(&monitor);assert(!monitor.getTask()->done);}
 LagiGigralyphVolley::Update(&monitor);assert(monitor.getTask()->done&&!actor.shared->fd&&safety==1);
}
