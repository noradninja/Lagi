#include <array>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
using u32=std::uint32_t;using s16=std::int16_t;
static std::vector<unsigned char> prg;
struct File{u32 getSaturnPtr(u32 a){return a;}}file;
static auto* g_BTL_A5_2=&file;
static u32 readSaturnU32(u32 a){auto i=a-0x06054000;return u32(prg.at(i))*0x1000000+u32(prg.at(i+1))*0x10000+u32(prg.at(i+2))*256+prg.at(i+3);}
struct Animation{unsigned m4_numFrames=20;};
struct Model{unsigned id;Animation* m30_pCurrentAnimation{};unsigned m16_previousAnimationFrame{};};
static std::vector<std::string> events;
static void stepAnimation(Model* m){events.push_back("step:"+std::to_string(m->id));}
struct Shared{unsigned fb=2,fc{};};
struct Actor {
 std::vector<Model> models{{0},{1},{2},{3},{4}};
 unsigned flags{},modelForm=1;std::array<unsigned,4> groupFlags{};Shared* shared{};
 bool playDamageAnimationTable(unsigned index,u32 table,bool advance){assert(!advance);events.push_back("reset:"+std::to_string(index)+":"+std::to_string(readSaturnU32(table)));return true;}
 #include "../src/integration/lagi_gigralyph_animation.inc"
};
int main(int argc,char** argv){
 assert(argc==2);std::ifstream f(argv[1],std::ios::binary);prg.assign(std::istreambuf_iterator<char>(f),{});
 Actor a;Shared shared;a.shared=&shared;Animation animation;
 for(auto& m:a.models){m.m30_pCurrentAnimation=&animation;m.m16_previousAnimationFrame=18;}
 // No loop until the original previous-frame completion boundary is reached.
 a.modelForm=2;a.flags=0x40000000;assert(a.updateFormAnimations());
 assert((events==std::vector<std::string>{"step:4","step:3","step:2","step:1","step:0"}));assert(a.flags==0x40000000);
 events.clear();a.models[1].m16_previousAnimationFrame=19;assert(a.updateFormAnimations());
 assert(events.size()==10 && events[0]=="reset:4:1944" && events[3]=="reset:1:1932" && events[4]=="reset:0:1928");
 assert(!(a.flags&0x40000000));
 // Morphing skips every animation, including hit-flag consumption.
 events.clear();a.flags=0x40000010;assert(a.updateFormAnimations());assert(events.empty()&&a.flags==0x40000010);
 // Form 3's pinned state advances just core and group 3.
 a.modelForm=3;a.flags=0x40000000;a.groupFlags[0]=0x800;assert(a.updateFormAnimations());
 assert((events==std::vector<std::string>{"step:0","step:4"}) && !a.flags);
 // FB holds group2; FC=0 releases group1; core restarts independently.
 events.clear();a.groupFlags={0,0x400,0x400,0};a.models[4].m16_previousAnimationFrame=19;
 assert(a.updateFormAnimations());assert(events.size()==8);assert(events[0].find("reset:2:")==0&&events[1].find("reset:0:")==0&&events[2].find("reset:1:")==0);
 assert(a.groupFlags[0]==0x100&&a.groupFlags[1]==0&&a.groupFlags[2]==0x400);
 // Final death chooses four reverse-order animations plus the core once.
 events.clear();a.modelForm=4;a.flags=0xc0000000;assert(a.updateFormAnimations());
 assert(events.size()==10&&events[0]=="reset:4:2168"&&events[3]=="reset:1:2156"&&events[4]=="reset:0:2152");
 assert(a.flags==0x80000000);events.clear();assert(a.updateFormAnimations());assert(events.size()==5);
 // No current animation counts as complete; signed previous frame is respected.
 a.models[1].m30_pCurrentAnimation=nullptr;a.models[1].m16_previousAnimationFrame=0;assert(a.animationComplete(1));
 a.models[1].m16_previousAnimationFrame=0xfffe;assert(!a.animationComplete(1));
}
