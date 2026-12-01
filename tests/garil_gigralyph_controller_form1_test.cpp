#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <vector>
using u8=std::uint8_t;using eBattleModes=int;
static int observedMode=-1;static void battleEngine_SetBattleMode(int v){observedMode=v;}
struct File{unsigned getSaturnPtr(unsigned a){return a;}}file;static auto* gCommonFile=&file;
static int readSaturnS16(unsigned a){assert(a==0x00201862);return 2500;}
struct Turn{int m0=11,m2=22,m4=33,m8=44;};
struct s_battleEngine{struct{bool m20_battleIntroRunning{},m80{};}m188_flags;Turn storage;Turn* m3CC=&storage;};
struct Controller{struct{u8 command{},signal{},fb{},fc{},fd{},route{},f5{},fa{};int cumulativeDamage=55,largeHP=66;}shared;u8 mode=1;
#include "../src/integration/lagi_gigralyph_controller_form1.inc"
};
int main(int argc,char** argv){assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<unsigned char> p(std::istreambuf_iterator<char>(f),{});auto word=[&](unsigned a){return unsigned(p.at(a-0x06054000))*256+p.at(a+1-0x06054000);};assert(word(0x0605455e)==135&&word(0x06054600)==0xe04b&&word(0x06054562)==0xfa);
 for(unsigned fb=0;fb<8;++fb)for(unsigned fc=0;fc<4;++fc)for(unsigned fd=0;fd<3;++fd){
  Controller c;s_battleEngine e;c.shared.fb=static_cast<u8>(fb);c.shared.fc=static_cast<u8>(fc);c.shared.fd=static_cast<u8>(fd);observedMode=-1;
  c.stepControllerFirstForm(e);const auto expected=fb==2?5:fb==3?4:fb==4?(fd==1?2:fc>1?3:1):0;
  assert(c.shared.command==expected&&e.m3CC->m4==33);
  if(expected){assert(c.mode==3&&observedMode==((expected==2||expected==3)?7:9));assert(!e.m3CC->m0&&!e.m3CC->m8);}
  if(fb==1)assert(c.shared.route==1&&c.shared.fb==4&&!e.m3CC->m0&&!e.m3CC->m8&&c.mode==1&&observedMode==-1);
  if(fb==2)assert(c.shared.fb==1&&e.m3CC->m2==135);
  if(fb==3)assert(c.shared.fb==2&&e.m3CC->m2==75);
  if(fb==4&&fd!=1){if(fc>1)assert(c.shared.fb==3&&!c.shared.fc);else assert(c.shared.fb==1&&c.shared.fc==fc+1&&c.shared.fd==1);}
 }
 for(unsigned fb=0;fb<8;++fb){Controller c;s_battleEngine e;c.shared.signal=1;c.shared.fb=static_cast<u8>(fb);e.m188_flags.m80=true;c.stepControllerFirstForm(e);assert(c.shared.fb==6&&e.m3CC->m2==135&&!e.m3CC->m8&&!e.m3CC->m0&&e.m3CC->m4==33&&c.mode==3);
  if(fb==2||fb==3)assert(c.shared.command==5&&observedMode==9&&c.shared.largeHP==66);else assert(c.shared.command==6&&observedMode==7&&c.shared.f5==3&&c.shared.fa==2&&!c.shared.cumulativeDamage&&c.shared.largeHP==2500);
 }
 for(unsigned gate=0;gate<3;++gate){Controller c;s_battleEngine e;c.shared.fb=4;if(gate==0)e.m188_flags.m20_battleIntroRunning=true;else if(gate==1)e.m188_flags.m80=true;else e.m3CC->m8=0;c.stepControllerFirstForm(e);assert(!c.shared.command&&c.mode==1);}
}
