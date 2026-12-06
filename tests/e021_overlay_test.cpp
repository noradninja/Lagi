#include <algorithm>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
using s32=std::int32_t;
struct sSaturnPtr{unsigned address;};struct sTownObject{};struct npcFileDeleter{};struct Setup{};static Setup setup;
static std::vector<std::uint8_t> mounted,loaded;static unsigned constructors{},destructors{},bindings{},decodes{},preflights{};
struct sTownOverlay{
    std::string m_name;std::uint8_t* m_data{};unsigned m_dataSize{},m_base=0x06054000;
    std::vector<const Setup*> mTownSetups;
    explicit sTownOverlay(const char* name):m_name(name){++constructors;if(!loaded.empty()){m_data=new std::uint8_t[loaded.size()];m_dataSize=loaded.size();std::copy(loaded.begin(),loaded.end(),m_data);}}
    ~sTownOverlay(){++destructors;}
    virtual sTownObject* createObjectTaskFromEA_siblingTaskWithEAArgWithCopy(npcFileDeleter*,sSaturnPtr,s32,sSaturnPtr)=0;
    virtual sTownObject* createObjectTaskFromEA_subTaskWithEAArg(npcFileDeleter*,sSaturnPtr,s32,sSaturnPtr)=0;
    sSaturnPtr getSaturnPtr(unsigned address){return {address};}
};
static sTownOverlay* gCurrentTownOverlay{};static int owner;static int* townDebugTask2=&owner;
static bool linked{},admit=true,bind=true;
static bool e021Linked(const void* p){return linked&&p==&owner;}
namespace lagi::platform::logging {void writef(const char*){assert(false);}}
namespace lagi{struct E021MountedAdmission{struct{unsigned setup;}grid;};}
static bool lagiPreflightE021MountedScene(lagi::E021MountedAdmission& out,std::vector<std::uint8_t>* bytes){++preflights;if(!admit)return false;out.grid.setup=0x0605e7bc;*bytes=mounted;return true;}
static bool lagiAssembleE021ScriptFunctions(sTownOverlay& o){assert(o.m_name=="TWN_E021.PRG");++bindings;return bind;}
static const Setup* readTownSetup(sSaturnPtr p,int count){assert(p.address==0x0605e7bc&&count==1);++decodes;return &setup;}
#include "../src/integration/lagi_e021_overlay.inc"
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);mounted.assign(std::istreambuf_iterator<char>(f),{});assert(mounted.size()==67540);loaded=mounted;
    admit=false;assert(!lagiPrepareE021TownOverlay()&&!constructors&&!decodes);admit=true;
    loaded.clear();assert(!lagiPrepareE021TownOverlay()&&constructors==1&&destructors==1&&!bindings);
    loaded=mounted;loaded[0]^=1;assert(!lagiPrepareE021TownOverlay()&&constructors==2&&destructors==2&&!bindings);
    loaded=mounted;bind=false;assert(!lagiPrepareE021TownOverlay()&&constructors==3&&destructors==3&&bindings==1&&!decodes);bind=true;
    auto* first=lagiPrepareE021TownOverlay();assert(first&&constructors==4&&decodes==1&&bindings==2&&!gCurrentTownOverlay);
    for(unsigned i=0;i<100;++i)assert(lagiPrepareE021TownOverlay()==first);
    assert(constructors==4&&decodes==1&&bindings==102&&!gCurrentTownOverlay);
    gCurrentTownOverlay=first;linked=true;auto n=preflights;assert(!lagiPrepareE021TownOverlay()&&preflights==n);linked=false;
    mounted[0]^=1;assert(!lagiPrepareE021TownOverlay()&&gCurrentTownOverlay==first&&bindings==102);mounted[0]^=1;
    bind=false;assert(!lagiPrepareE021TownOverlay()&&bindings==103);bind=true;assert(lagiPrepareE021TownOverlay()==first&&decodes==1);
    gCurrentTownOverlay=nullptr;delete e021TownOverlay;e021TownOverlay=nullptr;assert(destructors==constructors);
}
