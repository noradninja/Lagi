#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <vector>
using u32=std::uint32_t;using u8=std::uint8_t;using s8=std::int8_t;using s16=std::int16_t;using eBattleModes=int;
static u32 nextRandom{};static unsigned randomCalls{};static u32 randomNumber(){++randomCalls;return nextRandom;}
static int observedMode=-1,moveDirection=-1,moveDuration=-1;static void battleEngine_SetBattleMode(int v){observedMode=v;}static void battleEngine_initiateEnemyMoveDragon(s8 d,s16 t){moveDirection=d;moveDuration=t;}
struct File{unsigned getSaturnPtr(unsigned a){return a;}}file;static auto* gCommonFile=&file;static auto* g_BTL_A5_2=&file;
static std::vector<unsigned char> original;static u8 readSaturnU8(unsigned a){return original.at(a-0x06054000);}static int readSaturnS16(unsigned a){assert(a==0x00201874||a==0x00201864);return a==0x00201874?3500:2500;}
struct Turn{int m0=11,m2=22,m4=33,m8=44;};struct s_battleEngine{struct{bool m20_battleIntroRunning{},m80{};}m188_flags;Turn storage;Turn* m3CC=&storage;int m22C_dragonCurrentQuadrant{};eBattleModes m38C_battleMode=9;};
struct Controller{struct{u8 command{},signal{},fb{},fc{},fd{},fe{},ff{},f8{},route{},f5{},fa{},form=2;int cumulativeDamage=55,largeHP=66;}shared;u8 mode=1;
#include "../src/integration/lagi_gigralyph_controller_form1.inc"
#include "../src/integration/lagi_gigralyph_controller_form2.inc"
#include "../src/integration/lagi_gigralyph_controller_form3.inc"
};
int main(int argc,char** argv){assert(argc==2);std::ifstream f(argv[1],std::ios::binary);original.assign(std::istreambuf_iterator<char>(f),{});
 auto word=[&](unsigned a){return unsigned(readSaturnU8(a))*256+readSaturnU8(a+1);};assert(word(0x06054de8)==0x1999&&word(0x06054dea)==0x3333&&word(0x06054f0c)==0x4ccc&&word(0x06054cb2)==0xb333&&word(0x06054f1a)==0xa666);
 for(int engineMode:{0,3,9})for(int q=0;q<4;++q){Controller c;s_battleEngine e;e.m38C_battleMode=engineMode;e.m22C_dragonCurrentQuadrant=q;e.m188_flags.m20_battleIntroRunning=true;c.stepControllerThirdForm(e);assert(c.shared.command==((engineMode==0||engineMode==3)&&q==2?14:0));}
 for(unsigned fd=0;fd<3;++fd)for(int q=0;q<4;++q)for(u32 roll:{0u,0x1998u,0x1999u,0x3332u,0x3333u,0x4ccbu,0x4cccu,0xa665u,0xa666u,0xffffu}){
  Controller c;s_battleEngine e;e.m3CC->m2=5;e.m22C_dragonCurrentQuadrant=q;c.shared.fd=static_cast<u8>(fd);c.shared.fb=1;c.shared.fc=4;nextRandom=roll;randomCalls=0;moveDirection=-1;observedMode=-1;c.stepControllerThirdForm(e);
  assert(c.shared.fb==2&&!c.shared.fc&&e.m3CC->m4==33&&!e.m3CC->m0&&!e.m3CC->m8);
  if(fd==1){assert(!randomCalls&&c.shared.command==(q?8:0));continue;}
  assert(randomCalls==1);
  if(roll<0x1999)assert(c.shared.command==12&&moveDirection==1&&moveDuration==90&&c.mode==1);
  else if(roll<0x3333)assert(c.shared.command==12&&moveDirection==2&&moveDuration==90);
  else if(roll<0x4ccc){if(q==1||q==3)assert(c.shared.command==12&&moveDirection==3&&moveDuration==120);else assert(c.shared.command==(q==0?8:11));}
  else if(roll<0xa666)assert(c.shared.command==1&&c.shared.fd==1);
  else assert(c.shared.command==(q?8:0));
 }
 for(unsigned fd:{0u,1u})for(u32 roll:{0xb332u,0xb333u}){Controller c;s_battleEngine e;e.m3CC->m2=5;e.m22C_dragonCurrentQuadrant=2;c.shared.fb=1;c.shared.fc=1;c.shared.f8=2;c.shared.fd=static_cast<u8>(fd);nextRandom=roll;randomCalls=0;c.stepControllerThirdForm(e);assert(c.shared.command==(!fd&&roll>=0xb333?12:8));assert(randomCalls==(!fd?1u:0u));}
 {Controller c;s_battleEngine e;c.shared.fb=1;c.shared.fc=1;c.stepControllerThirdForm(e);assert(c.shared.command==7&&c.shared.fa==2&&c.shared.f5==4&&c.mode==3&&!e.m3CC->m4);}
 {Controller c;s_battleEngine e;c.shared.signal=3;c.stepControllerThirdForm(e);assert(c.shared.command==7&&c.shared.fa==4&&c.shared.f5==4&&c.shared.largeHP==3500&&!c.shared.cumulativeDamage&&e.m3CC->m8==44);}
}
