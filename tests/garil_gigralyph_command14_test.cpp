#include <array>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
using u32=std::uint32_t;using s16=std::int16_t;
static std::vector<unsigned char> prg;
struct File{u32 getSaturnPtr(u32 ea){return ea;}}file;
static auto* g_BTL_A5_2=&file;
static u32 readSaturnU16(u32 ea){auto i=ea-0x6054000;return u32(prg.at(i))*256+prg.at(i+1);}
static u32 readSaturnU32(u32 ea){return readSaturnU16(ea)*65536+readSaturnU16(ea+2);}
namespace lagi{static s16 gigralyphSignedWord(int v){unsigned n=unsigned(v)&65535;return static_cast<s16>(n<32768?int(n):int(n)-65536);}}
static std::vector<std::string> events;
struct Animation{unsigned m2_numBones=1;};
struct Model{unsigned id{},m12_numBones=1,mA_animationFlags{};void(*m18_drawFunction)(Model*){};};
struct Bundle{Animation animation;Animation* getAnimation(u32){return &animation;}}bundle;
static bool setupPoseInterpolation(Model* m,unsigned n){assert(n==9);events.push_back("transition:"+std::to_string(m->id));return true;}
static void setupModelAnimation(Model* m,Animation*){events.push_back("setup:"+std::to_string(m->id));}
static void lagiGigralyphInterpolatedDraw(Model*){}
static void stepAnimation(Model* m){events.push_back("step:"+std::to_string(m->id));}
static void updateAndInterpolateAnimation(Model* m){events.push_back("interpolate:"+std::to_string(m->id));}
static void playSystemSoundEffect(int n){assert(n==0x76);events.push_back("sound");}
enum eBattleModes{Mode7=7};static void battleEngine_SetBattleMode(eBattleModes mode){assert(mode==Mode7);events.push_back("mode7");}
struct s_battleEngine{struct{bool m20_battleIntroRunning{},m2_needToSortEnemiesByDistanceFromDragon{};}m188_flags;};
struct Shared{unsigned command=14;};struct Target{unsigned m50_flags=0x123;};struct Group{unsigned registered=1;std::array<Target,1> records;};
struct Actor{
 std::array<Model,5> models{{{0},{1},{2},{3},{4}}};std::array<Group,4> groups;std::array<unsigned,4> groupFlags{};
 std::array<s16,4> formTimers{};struct{unsigned phase{};}command13;Shared* shared{};unsigned modelForm=3;
 Bundle* m0_fileBundle=&bundle;bool complete{};
 bool animationComplete(unsigned index){assert(index==1);return complete;}
 bool playDamageAnimation(unsigned index,u32 key,bool advance){assert(!advance);events.push_back("animation:"+std::to_string(index)+":"+std::to_string(key));return true;}
 #include "../src/integration/lagi_gigralyph_command14.inc"
};
int main(int argc,char** argv){
 assert(argc==2);std::ifstream f(argv[1],std::ios::binary);prg.assign(std::istreambuf_iterator<char>(f),{});
 Shared shared;Actor a;a.shared=&shared;s_battleEngine engine;
 assert(a.stepCommand14(engine));assert(a.command13.phase==1&&a.groupFlags[0]==0x800);
 assert(events.size()==8&&events[0]=="animation:3:2004"&&events[1]=="animation:2:2000"&&events[2]=="sound"&&events[3]=="animation:1:1996"&&events.back()=="sound");
 assert(a.groups[0].records[0].m50_flags==0x100123&&engine.m188_flags.m2_needToSortEnemiesByDistanceFromDragon);
 events.clear();assert(a.stepCommand14(engine));assert(a.command13.phase==1&&events.size()==3);
 a.complete=true;assert(a.stepCommand14(engine));assert(a.command13.phase==2);
 events.clear();engine.m188_flags.m20_battleIntroRunning=true;assert(a.stepCommand14(engine));assert(events.empty());
 engine.m188_flags.m20_battleIntroRunning=false;assert(a.stepCommand14(engine));assert(a.command13.phase==3&&events.front()=="mode7");
 events.clear();assert(a.stepCommand14(engine));assert(a.command13.phase==4&&a.formTimers[0]==9&&a.groups[0].records[0].m50_flags==0x123);
 const unsigned order[]={1,3,2,4};assert(events.size()==11);for(unsigned i=0;i<4;++i){assert(events[3+2*i]=="transition:"+std::to_string(order[i]));assert(a.models[order[i]].m18_drawFunction==&lagiGigralyphInterpolatedDraw);}
 for(unsigned i=0;i<8;++i){assert(a.stepCommand14(engine));assert(shared.command==14);}
 assert(a.stepCommand14(engine));assert(!shared.command&&!a.command13.phase&&!a.formTimers[0]&&!a.groupFlags[0]);
 // Both blocked sides take the native phase4 early exit without start sounds.
 Actor held;Shared heldShared;held.shared=&heldShared;held.groupFlags[1]=held.groupFlags[2]=0x400;
 events.clear();assert(held.stepCommand14(engine));assert(held.command13.phase==4&&events.empty());assert(held.stepCommand14(engine));assert(!heldShared.command);
 // One blocked side suppresses initial targeting lock and the first sound.
 Actor one;Shared oneShared;one.shared=&oneShared;one.groupFlags[2]=0x400;events.clear();assert(one.stepCommand14(engine));
 assert(one.groups[0].records[0].m50_flags==0x123&&events.size()==6&&events.front()=="animation:2:2000"&&events.back()=="sound");
}
