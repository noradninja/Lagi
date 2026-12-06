#include "lagi/e021_binding_contract.h"
#include "lagi/e021_scene_preflight.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <map>
using namespace lagi;
struct Functions {struct Named{void(*func)();};std::map<unsigned,Named> m_zeroArg,m_oneArg,m_oneArgPtr,m_twoArg,m_threeArg,m_fourArg;};
static auto& map(Functions& f,unsigned arity){switch(arity){case 0:return f.m_zeroArg;case 1:return f.m_oneArg;case 2:return f.m_twoArg;default:return f.m_threeArg;}}
static void handler(){}
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>(f),{});
    std::vector<E021ScriptRecord> records;assert(decodeE021Script({bytes.data(),bytes.size(),0x06054000},0x06054174,records));
    Functions kernel,overlay;for(auto& b:e021Bindings)map(b.kernel?kernel:overlay,b.arity)[b.address]={handler};
    assert(validateE021Bindings(kernel,overlay,records));
    for(auto& b:e021Bindings){auto& m=map(b.kernel?kernel:overlay,b.arity);m[b.address]={nullptr};assert(!validateE021Bindings(kernel,overlay,records));m.erase(b.address);assert(!validateE021Bindings(kernel,overlay,records));m[b.address]={handler};
        if(!b.kernel){auto& shadow=map(kernel,b.arity);shadow[b.address]={handler};assert(!validateE021Bindings(kernel,overlay,records));shadow.erase(b.address);if(b.arity==1){kernel.m_oneArgPtr[b.address]={handler};assert(!validateE021Bindings(kernel,overlay,records));kernel.m_oneArgPtr.erase(b.address);}}
    }
    for(auto& r:records)if(r.opcode==7){auto target=r.target;r.target=0x06000000;assert(!validateE021Bindings(kernel,overlay,records));r.target=target;auto arity=r.arity;++r.arity;assert(!validateE021Bindings(kernel,overlay,records));r.arity=arity;}
    overlay.m_fourArg[1]={handler};assert(!validateE021Bindings(kernel,overlay,records));overlay.m_fourArg.clear();assert(validateE021Bindings(kernel,overlay,records));
}
