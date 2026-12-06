#include "lagi/e021_audio_exit.h"
#include "lagi/e021_native_playback.h"
#include <array>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>
using s32=std::int32_t;
struct Overlay{std::string m_name="TWN_E021.PRG";};static Overlay overlay;static Overlay* gCurrentTownOverlay=&overlay;
static int owner;static int* townDebugTask2=&owner;
static unsigned submitted{},logs{};static bool accept=true;static std::uint64_t generation{};
bool lagiQueueE021ExitRamp(std::uint64_t g,int duration){assert(g==generation);if(duration!=2)return false;++submitted;return accept;}
namespace lagi::platform::logging{void writef(const char*){++logs;}}
struct sKernelScriptFunctions{struct Named{s32(*func)(s32);const char* name;};std::map<unsigned,Named> m_oneArg;};
#include "../src/integration/lagi_e021_audio_script.inc"
static std::vector<unsigned char> read(const char* path){std::ifstream f(path,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){
    assert(argc==3);auto main=read(argv[1]),prg=read(argv[2]);
    auto w=[](const auto& b,unsigned o){return unsigned(b.at(o))*256+b.at(o+1);};
    auto mw=[&](unsigned a){return w(main,a-0x06006000);};
    assert(mw(0x0602c26e)==0xed07&&mw(0x0602c272)==0xec05&&mw(0x0602c2ac)==0x7dff&&mw(0x0602c2ae)==0x4d11);
    assert(mw(0x0602c2c2)==0x6543&&mw(0x0602c2c4)==0xe400&&mw(0x0602c2c6)==0xafcf);
    assert(w(prg,0x06054b64-0x06054000)==0x0602&&w(prg,0x06054b66-0x06054000)==0xc2be&&w(prg,0x06054b6a-0x06054000)==2);
    std::vector<std::array<int,4>> commands;
    auto queue=[&](int type,int slot,int target,int duration){commands.push_back({type,slot,target,duration});};
    for(int duration=-10;duration<=10;++duration)if(duration!=2)assert(!lagi::emitE021ExitRamp(duration,queue)&&commands.empty());
    assert(lagi::emitE021ExitRamp(2,queue)&&commands.size()==8);
    for(unsigned i=0;i<8;++i)assert((commands[i]==std::array<int,4>{5,int(7-i),0,2}));
    sKernelScriptFunctions funcs;lagiBindE021AudioScriptFunctions(funcs);auto call=funcs.m_oneArg.at(0x0602c2be).func;
    using namespace lagi;
    assert(call(2)==-1&&!submitted);overlay.m_name="TWN_E011.PRG";assert(call(2)==-1&&!submitted);
    overlay.m_name="TWN_E021.PRG";auto t=e021NativePlayback.begin(&owner);generation=t.generation;
    assert(call(1)==-1&&!submitted&&logs==1&&e021NativePlayback.phase()==E021ScenePhase::failed&&e021NativePlayback.retire(t));
    t=e021NativePlayback.begin(&owner);generation=t.generation;
    assert(call(2)==0&&submitted==1);accept=false;assert(call(2)==-1&&submitted==2&&logs==2&&e021NativePlayback.phase()==E021ScenePhase::failed);
    gCurrentTownOverlay=nullptr;assert(call(2)==-1&&submitted==2);assert(e021NativePlayback.retire(t));
}
