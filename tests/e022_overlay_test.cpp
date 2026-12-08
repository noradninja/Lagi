#include <algorithm>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <string>
#include <vector>
#include "lagi/e022_mounted_admission.h"
using s32=std::int32_t;
struct sSaturnPtr{unsigned address;};struct sTownObject{};struct npcFileDeleter{};struct Setup{};static Setup setup;
template<class F>struct Entry{F func;const char* name;};
struct sKernelScriptFunctions{
    std::map<unsigned,Entry<s32(*)()>> m_zeroArg;
    std::map<unsigned,Entry<s32(*)(s32)>> m_oneArg;
    std::map<unsigned,Entry<s32(*)(sSaturnPtr)>> m_oneArgPtr;
    std::map<unsigned,Entry<s32(*)(s32,s32)>> m_twoArg;
    std::map<unsigned,Entry<s32(*)(s32,s32,s32)>> m_threeArg;
    std::map<unsigned,Entry<s32(*)(s32,s32,s32,s32)>> m_fourArg;
}gKernelScriptFunctions;
static std::vector<std::uint8_t> mounted,loaded;static unsigned constructors{},destructors{},decodes{},preflights{};
struct sTownOverlay{
    std::string m_name;std::uint8_t* m_data{};unsigned m_dataSize{},m_base=0x06054000;
    std::vector<const Setup*> mTownSetups;sKernelScriptFunctions overlayScriptFunctions;
    explicit sTownOverlay(const char* name):m_name(name){++constructors;if(!loaded.empty()){m_data=new std::uint8_t[loaded.size()];m_dataSize=loaded.size();std::copy(loaded.begin(),loaded.end(),m_data);}}
    ~sTownOverlay(){++destructors;}
    virtual sTownObject* createObjectTaskFromEA_siblingTaskWithEAArgWithCopy(npcFileDeleter*,sSaturnPtr,s32,sSaturnPtr)=0;
    virtual sTownObject* createObjectTaskFromEA_subTaskWithEAArg(npcFileDeleter*,sSaturnPtr,s32,sSaturnPtr)=0;
    sSaturnPtr getSaturnPtr(unsigned address){return {address};}
};
static sTownOverlay* gCurrentTownOverlay{};static bool admit=true;
namespace lagi::platform::logging{void writef(const char*){assert(false);}}
bool lagiPreflightE022MountedScene(lagi::E022MountedAdmission& out,std::vector<std::uint8_t>* bytes){++preflights;if(!admit)return false;out.startup.setup=0x0605e008;*bytes=mounted;return true;}
static s32 zero(){return 0;}static s32 one(s32){return 0;}static s32 two(s32,s32){return 0;}
void lagiBindE022CameraScriptFunctions(sKernelScriptFunctions& f){f.m_twoArg[0x0605bbb8]={two,"light"};f.m_oneArg[0x0605be20]={one,"fade in"};f.m_oneArg[0x0605be98]={one,"fade out"};}
void lagiBindE022DragonScriptFunctions(sKernelScriptFunctions& f){f.m_oneArg[0x060586b2]={one,"dragon"};}
static const Setup* readTownSetup(sSaturnPtr p,int count){assert(p.address==0x0605e008&&count==1);++decodes;return &setup;}
#include "../src/integration/lagi_e022_overlay.inc"
int main(int argc,char** argv){
    assert(argc==2);std::ifstream in(argv[1],std::ios::binary);assert(in);mounted.assign(std::istreambuf_iterator<char>(in),{});loaded=mounted;
    gKernelScriptFunctions.m_zeroArg[0x0603011e]={zero,"terminate"};gKernelScriptFunctions.m_oneArg[0x0600ccb4]={one,"init"};gKernelScriptFunctions.m_oneArg[0x0602c2ca]={one,"sound"};gKernelScriptFunctions.m_twoArg[0x060144c0]={two,"grid"};
    lagi::E022ScriptServices s{one,one,zero,zero,zero,zero,zero,zero};
    admit=false;assert(!lagiPrepareE022TownOverlay(s)&&constructors==0);admit=true;
    loaded[0]^=1;assert(!lagiPrepareE022TownOverlay(s)&&constructors==destructors&&!decodes);loaded=mounted;
    assert(!lagiPrepareE022TownOverlay({})&&constructors==destructors&&!decodes);
    auto* first=lagiPrepareE022TownOverlay(s);assert(first&&decodes==1&&!gCurrentTownOverlay&&lagi::validateE022Bindings(gKernelScriptFunctions,first->overlayScriptFunctions));
    auto missing=s;missing.closeStream=nullptr;assert(!lagiPrepareE022TownOverlay(missing)&&lagi::validateE022Bindings(gKernelScriptFunctions,first->overlayScriptFunctions));
    for(int i=0;i<100;++i){assert(lagiPrepareE022TownOverlay(s)==first);}assert(decodes==1);
    gCurrentTownOverlay=first;auto n=preflights;assert(!lagiPrepareE022TownOverlay(s)&&preflights==n);gCurrentTownOverlay=nullptr;
    mounted[0]^=1;assert(!lagiPrepareE022TownOverlay(s));mounted[0]^=1;
    gKernelScriptFunctions.m_oneArg[0x06057444]={one,"shadow"};assert(!lagiPrepareE022TownOverlay(s));gKernelScriptFunctions.m_oneArg.erase(0x06057444);
    assert(lagiPrepareE022TownOverlay(s)==first);delete e022TownOverlay;e022TownOverlay=nullptr;assert(constructors==destructors);std::cout<<"E022 staged overlay construction and callback publication: PASS\n";
}
