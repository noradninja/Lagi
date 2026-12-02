#include <array>
#include <cassert>
#include <cstdint>
using s32=std::int32_t;
namespace lagi {
using Vec=std::array<s32,3>;
struct GigraParticleSeed{Vec position{},velocity{};unsigned type{};};
s32 formationAdd(s32 a,s32 b){return a+b;}
namespace tasks { template<class T,class F>void register_work_area_disposer(T*,F){} }
}
struct LagiGigralyphLargeActor {struct Shared{void* controller{};}* shared{};struct Group{int registered{};struct Record{lagi::Vec m10_position;};std::array<Record,1> records;};std::array<Group,4> groups{};void* m0_fileBundle{},*m4_vd1Allocation{};};
struct LagiGigralyphVolley {LagiGigralyphLargeActor* actor{};void* m0_fileBundle{},*m4_vd1Allocation{};bool done{};auto* getTask(){return this;}void markFinished(){done=true;}} monitor;
static LagiGigralyphLargeActor* siblingAnchor{};static bool allocate=true;static unsigned children{},particles{},rngCalls{},failChild=4;
template<class T>T* createSiblingTaskWithCopy(LagiGigralyphLargeActor* a){siblingAnchor=a;return allocate?&monitor:nullptr;}
bool createGigralyphVolleyProjectile(LagiGigralyphVolley* m,unsigned i,unsigned f){assert(m==&monitor&&i==children++&&f==1);return i!=failChild;}
lagi::Vec readGigralyphVector(const lagi::Vec& v){return v;}
unsigned randomNumber(){++rngCalls;return 0x1000;}
bool spawnGigraParticle(LagiGigralyphVolley* m,const lagi::GigraParticleSeed& seed){assert(m==&monitor&&seed.type==2&&seed.velocity[1]==-0x2000);++particles;return true;}
#include "../src/integration/lagi_gigralyph_volley_spawn.inc"
int main(){LagiGigralyphLargeActor a;LagiGigralyphLargeActor::Shared shared{&a};a.shared=&shared;a.groups[3].registered=1;a.m0_fileBundle=&a;a.m4_vd1Allocation=&a;assert(spawnGigralyphVolley(&a,1));assert(siblingAnchor==&a&&monitor.actor==&a&&children==4&&particles==20&&rngCalls==40);allocate=false;siblingAnchor=nullptr;assert(spawnGigralyphVolley(&a,1)&&siblingAnchor==&a&&children==4&&particles==20&&rngCalls==40);allocate=true;children=0;failChild=2;assert(!spawnGigralyphVolley(&a,1)&&monitor.done&&children==3&&particles==20);}
