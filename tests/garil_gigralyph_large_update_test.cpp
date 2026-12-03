#include <array>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <vector>
using u32=std::uint32_t;using u8=std::uint8_t;
static std::vector<unsigned char> original;
struct File{u32 getSaturnPtr(u32 a){return a;}}file;static auto* g_BTL_A5_2=&file;
static u8 readSaturnU8(u32 a){return original.at(a-0x06054000);}
struct s_battleEngine{unsigned m22C_dragonCurrentQuadrant{};};
struct Overlay{s_battleEngine* m4_battleEngine;};struct Manager{Overlay* m10_battleOverlay;}manager;static auto* gBattleManager=&manager;
struct Shared{unsigned command{},form{},signal{};bool constructionReady=true,fault{};};
struct LagiGigralyphLargeActor{
 Shared storage;Shared* shared=&storage;u32 nativeFrame{};unsigned modelForm=1,mode=1;
 struct {unsigned phase{};} command13;
 const char* failureStage{};
 bool largeFailure(const char* stage){if(!failureStage)failureStage=stage;return false;}
 void logLargeTransition(const char*) const {}
 struct Group{unsigned registered=2;struct{u8 m60{};}records[2];};std::array<Group,4> groups;
 std::vector<unsigned> calls;bool okay=true;
 #define COMMAND(n) bool stepCommand##n(s_battleEngine&){calls.push_back(n);return okay;}
 COMMAND(1) COMMAND(2) COMMAND(3) COMMAND(4) COMMAND(5) COMMAND(6) COMMAND(8)
 COMMAND(11) COMMAND(12) COMMAND(13) COMMAND(14) COMMAND(15)
 #undef COMMAND
 bool stepFirstFormTransition(s_battleEngine&){calls.push_back(71);return okay;}
 bool stepSecondFormTransition(s_battleEngine&){calls.push_back(72);return okay;}
 bool stepThirdFormTransition(s_battleEngine&){calls.push_back(73);return okay;}
 bool stepAmbientEffects(){calls.push_back(100);return true;}
 bool stepBodyPose(s_battleEngine&){calls.push_back(101);return true;}
 bool updateDamage(s_battleEngine&){calls.push_back(102);return true;}
 bool updateFormAnimations(){calls.push_back(103);return true;}
 bool updateFormMorph(){calls.push_back(104);return true;}
 #include "../src/integration/lagi_gigralyph_large_update.inc"
};
int main(int argc,char** argv){
 assert(argc==2);std::ifstream f(argv[1],std::ios::binary);original.assign(std::istreambuf_iterator<char>(f),{});
 auto word=[&](u32 a){return unsigned(readSaturnU8(a))*256+readSaturnU8(a+1);};
 assert(word(0x06059e24)==0x3be&&word(0x0605b76e)==0x3be); // weights and flash use current form
 assert(word(0x0605aada)==0x3be&&word(0x0605a98c)==0x0e14&&word(0x0605a992)==0x0e24);
 s_battleEngine engine;Overlay overlay{&engine};manager.m10_battleOverlay=&overlay;
 LagiGigralyphLargeActor actor;
 for(unsigned command=0;command<18;++command)for(unsigned form=1;form<5;++form) {
  actor.shared->command=command;actor.shared->form=form;actor.calls.clear();
  assert(actor.stepNativeCommand(engine));
  const unsigned expected=command==7?(form<=3?70+form:0):((command>=1&&command<=8)||(command>=11&&command<=15)?command:0);
  if(expected)assert((actor.calls==std::vector<unsigned>{expected}));else assert(actor.calls.empty());
 }
 for(unsigned form=0;form<5;++form)for(unsigned q=0;q<4;++q) {
  actor.modelForm=form;engine.m22C_dragonCurrentQuadrant=q;actor.shared->command=2;actor.calls.clear();
  assert(actor.stepLargeNativeFrame(engine));assert((actor.calls==std::vector<unsigned>{2,100,101,102,103,104}));
  for(unsigned g=0;g<4;++g)for(const auto& target:actor.groups[g].records)
   assert(target.m60==readSaturnU8(0x060b0854+16*form+4*g+q));
 }
 for(unsigned mode:{0u,2u,3u,4u,5u}) {
  actor.mode=mode;actor.calls.clear();assert(actor.stepLargeNativeFrame(engine));
  assert((actor.calls==std::vector<unsigned>{101,102,103,104}));
 }
 actor.mode=1;actor.nativeFrame=0xffffffffu;actor.calls.clear();actor.okay=false;
 LagiGigralyphLargeActor::Update(&actor);assert(actor.shared->fault&&!actor.nativeFrame&&(actor.calls==std::vector<unsigned>{2}));
}
