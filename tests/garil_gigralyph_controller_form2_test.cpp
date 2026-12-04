#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <vector>
using u8=std::uint8_t;using s8=std::int8_t;using s16=std::int16_t;using eBattleModes=int;
static int observedMode=-1,moveDirection=-1,moveDuration=-1;static void battleEngine_SetBattleMode(int v){observedMode=v;}static void battleEngine_initiateEnemyMoveDragon(s8 d,s16 t){moveDirection=d;moveDuration=t;}
struct File{unsigned getSaturnPtr(unsigned a){return a;}}file;static auto* gCommonFile=&file;static auto* g_BTL_A5_2=&file;
static std::vector<unsigned char> original;static u8 readSaturnU8(unsigned a){return original.at(a-0x06054000);}static int readSaturnS16(unsigned a){assert(a==0x00201874||a==0x00201864);return a==0x00201874?3500:2500;}
struct Turn{int m0=11,m2=22,m4=33,m8=44;};struct s_battleEngine{struct{bool m20_battleIntroRunning{},m80{};}m188_flags;Turn storage;Turn* m3CC=&storage;int m22C_dragonCurrentQuadrant{};};
struct Controller{struct{u8 command{},signal{},fb{},fc{},fd{},fe{},ff{},route{},f5{},fa{},form=2;int cumulativeDamage=55,largeHP=66;}shared;u8 mode=1;
#include "../src/integration/lagi_gigralyph_controller_form1.inc"
#include "../src/integration/lagi_gigralyph_controller_form2.inc"
};
int main(int argc,char** argv){assert(argc==2);std::ifstream f(argv[1],std::ios::binary);original.assign(std::istreambuf_iterator<char>(f),{});
 for(unsigned index=0;index<=8;++index){Controller c;s_battleEngine e;c.shared.fd=static_cast<u8>(index);c.stepControllerSecondForm(e);const int direction=readSaturnU8(0x060aef34+(index==8?0:index));assert(moveDirection==direction&&moveDuration==(direction==1||direction==2?45:60));assert(c.shared.fd==(index==8?1:index+1)&&c.shared.ff==1&&c.shared.command==12&&c.mode==1&&!e.m3CC->m8&&!e.m3CC->m0);}
 for(unsigned fb=0;fb<6;++fb){Controller c;s_battleEngine e;c.shared.fb=static_cast<u8>(fb);c.shared.signal=2;e.m188_flags.m80=true;c.stepControllerSecondForm(e);assert(c.shared.command==7&&c.shared.f5==4&&c.shared.fa==4&&c.shared.form==2&&c.shared.largeHP==3500&&!c.shared.cumulativeDamage&&c.mode==3&&observedMode==7&&e.m3CC->m8==44);}
 {Controller c;s_battleEngine e;c.shared.fe=1;c.shared.fa=2;c.stepControllerSecondForm(e);assert(c.shared.form==3&&c.shared.fa==2&&c.shared.command==7&&c.shared.f5==4&&observedMode==7&&!e.m3CC->m8&&!e.m3CC->m0&&!e.m3CC->m4);}
 for(unsigned fb:{2u,3u}){Controller c;s_battleEngine e;c.shared.fb=static_cast<u8>(fb);c.stepControllerSecondForm(e);assert(c.shared.command==(fb==2?5:4)&&c.shared.fb==(fb==2?5:2)&&c.shared.fe==(fb==2?1:0)&&e.m3CC->m2==60&&e.m3CC->m4==33&&observedMode==9);}
 for(int interval:{5,6})for(int q=0;q<4;++q)for(unsigned count=0;count<3;++count){Controller c;s_battleEngine e;c.shared.ff=1;c.shared.fc=static_cast<u8>(count);e.m3CC->m2=interval;e.m22C_dragonCurrentQuadrant=q;c.stepControllerSecondForm(e);
  if(interval>=6)assert(c.shared.command==3&&c.shared.fb==3&&!c.shared.fc&&c.shared.ff==1);
  else if(q==0)assert(c.shared.command==12&&c.shared.ff==2);
  else if(count>=2)assert(c.shared.command==3&&c.shared.fb==3&&!c.shared.fc&&!c.shared.ff);
  else assert(c.shared.command==8&&c.shared.fc==count+1&&!c.shared.ff);
 }
}
