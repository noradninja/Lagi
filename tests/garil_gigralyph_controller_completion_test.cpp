#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <vector>
using u8=std::uint8_t;using eBattleModes=int;
static int battleMode=-1;static void battleEngine_SetBattleMode(int v){battleMode=v;}
struct File{unsigned getSaturnPtr(unsigned a){return a;}}file;static auto* gCommonFile=&file;
static int readSaturnS16(unsigned a){assert(a==0x0020185c);return 1000;}
struct Turn{int m0=11,m2=22,m4=33,m8=44;};
struct s_battleEngine{struct{unsigned m100_attackAnimationFinished{},m20_battleIntroRunning{},m80{};}m188_flags;Turn storage;Turn* m3CC=&storage;};
struct Controller{struct{u8 command{},form{},fa=1,f5{},signal{},fb{},fc{},fd{},fe{},ff{},f8{};int cumulativeDamage=55,largeHP=66;}shared;u8 mode=3;bool retired{};auto* getTask(){return this;}void markFinished(){retired=true;}
#include "../src/integration/lagi_gigralyph_controller_completion.inc"
};
int main(int argc,char** argv){
 assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<unsigned char> p(std::istreambuf_iterator<char>(f),{});
 auto word=[&](unsigned a){return unsigned(p.at(a-0x06054000))*256+p.at(a+1-0x06054000);};
 assert(word(0x060554ea)==135&&word(0x060554ec)==0xf5&&word(0x06055616)==0xfb);
 for(unsigned form=0;form<=5;++form)for(unsigned phase=0;phase<=4;++phase){
  Controller c;s_battleEngine e;c.shared.form=static_cast<u8>(form);c.shared.f5=static_cast<u8>(phase);c.shared.fa=4;
  c.shared.signal=3;c.shared.fb=2;c.shared.fc=3;c.shared.fd=4;c.shared.fe=5;c.shared.ff=6;c.shared.f8=7;
  c.shared.command=8;c.completeControllerCommand(e);assert(c.mode==3&&!e.m188_flags.m100_attackAnimationFinished&&e.m3CC->m8==44);
  c.shared.command=0;c.completeControllerCommand(e);
  if(form==1&&phase==3){assert(c.shared.command==7&&c.shared.f5==4&&c.mode==3&&!e.m188_flags.m100_attackAnimationFinished);continue;}
  if(form==5){assert(c.mode==3&&!e.m188_flags.m100_attackAnimationFinished);continue;}
  assert(c.mode==4&&e.m188_flags.m100_attackAnimationFinished&&!c.retired);
  if(form==0||(form<=3&&phase==4)){
   assert(c.shared.form==4&&!c.shared.f5&&!c.shared.signal&&!c.shared.fc&&!c.shared.fd&&!c.shared.fe&&!c.shared.ff&&!c.shared.f8);
   assert(c.shared.fb==(form==0?2:0));
   assert(e.m3CC->m2==(form==0?135:form==1?60:57));
   if(form<=1)assert(!e.m3CC->m0&&!e.m3CC->m4&&!e.m3CC->m8);
   else assert(e.m3CC->m0==11&&e.m3CC->m4==33&&e.m3CC->m8==44);
  }else assert(c.shared.signal==3&&e.m3CC->m2==22);
 }
 Controller c;s_battleEngine e;e.m188_flags.m20_battleIntroRunning=1;c.shared.signal=7;c.stepControllerInitialForm(e);assert(!c.shared.command);
 e.m188_flags.m20_battleIntroRunning=0;e.m188_flags.m80=1;c.stepControllerInitialForm(e);assert(c.shared.command==13&&battleMode==7&&c.mode==3&&c.shared.largeHP==1000&&!c.shared.cumulativeDamage&&!e.m3CC->m8&&!e.m3CC->m0&&e.m3CC->m2==135&&e.m3CC->m4==33);
 for(unsigned signal:{0u,4u,254u,255u}){Controller final;s_battleEngine engine;final.shared.signal=static_cast<u8>(signal);final.stepControllerFinalWait(engine);assert(!engine.m3CC->m0&&!engine.m3CC->m2&&!engine.m3CC->m4&&!engine.m3CC->m8);assert(final.retired==(signal==255));assert(engine.m188_flags.m100_attackAnimationFinished==unsigned(signal==255));}
}
