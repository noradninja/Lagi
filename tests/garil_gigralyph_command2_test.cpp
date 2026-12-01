#include "lagi/native_two_model_morph.h"
#include "lagi/native_formation_motion.h"
#include <array>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <vector>
using s32=std::int32_t;using s16=std::int16_t;using u32=std::uint32_t;
static std::vector<unsigned char> prg;
struct File{u32 getSaturnPtr(u32 ea){return ea;}}file;
static auto* g_BTL_A5_2=&file;
static s32 readSaturnS32(u32 ea){auto i=ea-0x6054000;return lagi::formationSignedBits(u32(prg.at(i))*0x1000000+u32(prg.at(i+1))*0x10000+u32(prg.at(i+2))*256+prg.at(i+3));}
struct FP{s32 value{};s32 asS32()const{return value;}};
static unsigned samples{},lastPhase{};
// Deterministic sine seam: checks the exact phase argument and endpoint math,
// without claiming to validate the native trigonometric table itself.
static FP getSin(u32 phase){assert(phase<=1024);++samples;lastPhase=phase;return {s32(phase*64)};}
static unsigned text{},camera{};
static void battleEngine_displayAttackName(int index,int duration,int p){assert(index==6&&duration==30&&!p);++text;}
struct s_battleEngine{std::array<s32,3> mC_battleCenter{1,2,3};struct{bool m2000{};}m188_flags;};
static s_battleEngine* activeEngine{};
static void battleEngine_setupAttackCamera(std::array<s32,3>* center,int distance,int mode,int duration){assert(center==&activeEngine->mC_battleCenter&&distance==0x3c000&&!mode&&!duration);++camera;}
namespace lagi{static s16 gigralyphSignedWord(int v){return modelMorphSignedWord(unsigned(v));}}
struct Actor{
 struct{unsigned phase{};}command13;std::array<s16,4> formTimers{};s16 tweenFrame{},tweenDuration{};
 std::array<std::array<s32,3>,4> groupScale{};unsigned command=2;
 void finishCommand(){command=0;command13.phase=0;formTimers[0]=0;}
 #include "../src/integration/lagi_gigralyph_command2.inc"
};
int main(int argc,char** argv){
 assert(argc==2);std::ifstream f(argv[1],std::ios::binary);prg.assign(std::istreambuf_iterator<char>(f),{});
 s_battleEngine engine;activeEngine=&engine;Actor a;a.groupScale[3]={7,8,9};
 assert(a.stepCommand2(engine));assert(!text&&!camera&&!a.command13.phase);
 engine.m188_flags.m2000=true;assert(a.stepCommand2(engine));assert(text==1&&camera==1&&a.command13.phase==1&&a.tweenDuration==20);
 constexpr u32 tables[]={0x60afbbc,0x60afbd4,0x60afbec};
 for(unsigned pulse=0;pulse<3;++pulse){
  for(unsigned i=1;i<=20;++i){assert(a.stepCommand2(engine));assert(lastPhase==1024*i/20&&a.command13.phase==1);}
  assert(a.stepCommand2(engine));assert(a.command13.phase==2&&a.tweenFrame==20);
  for(unsigned group=0;group<3;++group)for(unsigned axis=0;axis<3;++axis)assert(a.groupScale[group][axis]==readSaturnS32(tables[group]+12+axis*4));
  for(unsigned i=19;i>0;--i){assert(a.stepCommand2(engine));assert(lastPhase==1024*i/20&&a.command13.phase==2);}
  assert(a.stepCommand2(engine));assert(!lastPhase&&!a.tweenFrame);
  assert(a.stepCommand2(engine));assert(a.command13.phase==(pulse<2?1u:3u));
  for(unsigned group=0;group<3;++group)for(unsigned axis=0;axis<3;++axis)assert(a.groupScale[group][axis]==readSaturnS32(tables[group]+axis*4));
 }
 assert(samples==120&&text==1&&camera==1&&(a.groupScale[3]==std::array<s32,3>{7,8,9}));
 assert(a.stepCommand2(engine));assert(!a.command&&!a.command13.phase&&!a.formTimers[0]);
}
