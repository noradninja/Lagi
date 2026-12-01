#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <vector>
using u32=std::uint32_t;using u8=std::uint8_t;using s8=std::int8_t;using s16=std::int16_t;using eBattleModes=int;
static u32 nextRandom{};static unsigned randomCalls{};static u32 randomNumber(){++randomCalls;return nextRandom;}
static int observedMode=-1,moveDirection=-1,moveDuration=-1;static void battleEngine_SetBattleMode(int v){observedMode=v;}static void battleEngine_initiateEnemyMoveDragon(s8 d,s16 t){moveDirection=d;moveDuration=t;}
struct File{unsigned getSaturnPtr(unsigned a){return a;}}file;static auto* gCommonFile=&file;static auto* g_BTL_A5_2=&file;
static std::vector<unsigned char> original;static u8 readSaturnU8(unsigned a){return original.at(a-0x06054000);}static int readSaturnS16(unsigned a){assert(a==0x00201872||a==0x00201862);return 3500;}
struct Turn{int m0=11,m2=22,m4=33,m8=44;};struct s_battleEngine{struct{bool m20_battleIntroRunning{},m80{};}m188_flags;Turn storage;Turn* m3CC=&storage;int m22C_dragonCurrentQuadrant{};eBattleModes m38C_battleMode=9;};
struct Controller{struct{u8 command{},signal{},fb{},fc{},fd{},fe{},ff{},f8{},route{},f5{},fa{},form=2;int cumulativeDamage=55,largeHP=66;}shared;u8 mode=1;
#include "../src/integration/lagi_gigralyph_controller_form1.inc"
#include "../src/integration/lagi_gigralyph_controller_form2.inc"
#include "../src/integration/lagi_gigralyph_controller_form3.inc"
#include "../src/integration/lagi_gigralyph_controller_form4.inc"
};
int main(int argc,char** argv){assert(argc==2);std::ifstream f(argv[1],std::ios::binary);original.assign(std::istreambuf_iterator<char>(f),{});
 auto word=[&](unsigned a){return unsigned(readSaturnU8(a))*256+readSaturnU8(a+1);};assert(word(0x06055232)==0x4ccc&&word(0x06055242)==0x9999&&word(0x06055368)==0x1999&&word(0x0605536e)==0x3333&&word(0x0605537e)==0xa666);
 for(unsigned index=0;index<=8;++index){Controller c;s_battleEngine e;c.shared.fd=static_cast<u8>(index);c.stepControllerFourthForm(e);const int direction=readSaturnU8(0x060aef34+(index==8?0:index));assert(moveDirection==direction&&moveDuration==(direction==1||direction==2?60:90));assert(c.shared.fd==(index==8?1:index+1)&&c.shared.ff==1&&c.shared.command==12&&c.mode==1&&!e.m3CC->m8&&!e.m3CC->m0);}
 for(int q=0;q<4;++q){Controller c;s_battleEngine e;c.shared.ff=2;e.m22C_dragonCurrentQuadrant=q;c.stepControllerFourthForm(e);if(q==0)assert(c.shared.command==12&&c.shared.ff==3);else assert(c.shared.command==(q==2?11:8)&&!c.shared.ff);}
 for(int q=0;q<4;++q)for(u32 roll:{0u,0x1998u,0x1999u,0x3332u,0x3333u,0x4ccbu,0x4cccu,0x9998u,0x9999u,0xa665u,0xa666u,0xffffu}){
  Controller c;s_battleEngine e;c.shared.fb=7;e.m22C_dragonCurrentQuadrant=q;nextRandom=roll;randomCalls=0;moveDirection=-1;c.stepControllerFourthForm(e);assert(randomCalls==1&&!e.m3CC->m8&&!e.m3CC->m0&&e.m3CC->m4==33);
  if(q==0)assert(c.shared.command==12&&moveDirection==(roll<0x4ccc?1:roll<0x9999?2:3)&&moveDuration==90);
  else if(roll<0x4ccc)assert(c.shared.command==12&&moveDirection==(roll<0x1999?1:roll<0x3333?2:3)&&moveDuration==90);
  else assert(c.shared.command==(roll<0xa666?11:8)&&observedMode==9&&c.mode==3);
 }
 for(u32 roll:{0xb332u,0xb333u}){Controller c;s_battleEngine e;c.shared.fb=7;c.shared.f8=1;e.m22C_dragonCurrentQuadrant=2;nextRandom=roll;c.stepControllerFourthForm(e);assert(c.shared.command==(roll<0xb333?11:12));}
 {Controller c;s_battleEngine e;c.shared.signal=4;e.m188_flags.m80=true;e.m3CC->m8=0;randomCalls=0;c.stepControllerFourthForm(e);assert(c.shared.command==15&&c.mode==5&&observedMode==2&&!randomCalls&&e.m3CC->m0==11);}
}
