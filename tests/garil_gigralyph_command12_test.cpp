#include "lagi/garil_gigralyph_commands.h"
#include "lagi/native_two_model_morph.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
using u32=std::uint32_t;using s32=std::int32_t;using s16=std::int16_t;
struct FP{s32 value;s32 asS32()const{return value;}};
static unsigned samples{},lastPhase{};
static FP getSin(u32 phase){assert(phase<4096);++samples;lastPhase=phase;return {s32(phase*16)};}
struct s_battleEngine{struct{s16 m68_rate=20;}m2E8_dragonMovementInterpolator2;unsigned m22C_dragonCurrentQuadrant{},m22E_dragonMoveDirection=1;struct{bool m400000=true;}m188_flags;};
struct Actor{
 unsigned modelForm=2,command=12;lagi::GigralyphCommand13 command13{};std::array<s16,4> formTimers{};
 s32 turnRollPhase{},turnRollIncrement{},turnRollAmplitude{};lagi::GigralyphVec rotation{};
 void finishCommand(){command=0;command13.phase=0;formTimers[0]=0;}
 #include "../src/integration/lagi_gigralyph_command12.inc"
};
int main(int argc,char** argv){
 assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<unsigned char> p((std::istreambuf_iterator<char>(f)),{});
 auto word=[&](u32 ea){auto i=ea-0x6054000;return unsigned(p.at(i))*256+p.at(i+1);};
 // Original native constants and engine movement-flag gate.
 assert(word(0x6060a76)==0&&word(0x6060a74)==0x800&&word(0x6060c74)==0xd32d);
 constexpr unsigned code[4][5]={{0,1,6,2,3},{0,0,6,4,4},{1,0,6,3,2},{1,1,6,5,5}};
 for(unsigned form=2;form<=4;++form)for(unsigned q=0;q<4;++q)for(unsigned d=1;d<=5;++d){
  Actor a;a.modelForm=form;s_battleEngine engine;engine.m22C_dragonCurrentQuadrant=q;engine.m22E_dragonMoveDirection=d;samples=0;
  assert(a.stepCommand12(engine));auto c=code[q][d-1];assert(unsigned(a.formTimers[2])==c&&a.command==12);
  if(c==6){assert(a.command13.phase==3&&!a.turnRollIncrement&&!a.turnRollAmplitude);assert(a.stepCommand12(engine)&&!samples);}
  else {
   const bool two=c==2||c==3;assert(a.command13.phase==(two?1u:2u));
   assert(a.turnRollAmplitude==((c==0||c==2||c==4)?0x1555555:-0x1555555));
   unsigned first=0;if(two){while(a.command13.phase==1){assert(a.stepCommand12(engine));assert(++first<=11);}assert(first==11&&samples==10);assert(a.turnRollAmplitude==(c==3?0x1555555:-0x1555555));}
   unsigned second=0;while(a.command13.phase==2){assert(a.stepCommand12(engine));assert(++second<=21);}
   assert(second==(two?11u:21u)&&a.command13.phase==3&&!a.turnRollPhase&&!a.rotation[2]&&!lastPhase);
  }
  engine.m188_flags.m400000=false;assert(a.stepCommand12(engine));assert(!a.command&&!a.command13.phase&&!a.formTimers[0]);
 }
 Actor invalid;s_battleEngine engine;engine.m2E8_dragonMovementInterpolator2.m68_rate=0;assert(!invalid.stepCommand12(engine));
}
