#include "lagi/e022_script_contract.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <vector>
struct Entry{void(*func)(){};};
using Map=std::map<unsigned,Entry>;
struct Functions{Map m_zeroArg,m_oneArg,m_oneArgPtr,m_twoArg,m_threeArg,m_fourArg;};
static void fn(){}
static Map& map(Functions& f,unsigned arity){return arity==0?f.m_zeroArg:arity==1?f.m_oneArg:f.m_twoArg;}
int main(int argc,char** argv){
    assert(argc==2);std::ifstream in(argv[1],std::ios::binary);assert(in);std::vector<std::uint8_t> p{std::istreambuf_iterator<char>(in),{}};
    auto valid=[&]{return lagi::validateE022Script(p.data(),p.size());};assert(valid());
    auto corrupt=[&](unsigned at){p.at(at)^=1;assert(!valid());p.at(at)^=1;};
    unsigned calls=0;
    for(const auto& r:lagi::e022ScriptRecords){corrupt(r.offset);if(r.opcode==7){++calls;corrupt(r.offset+1);auto q=(r.offset+5)&~3u;for(unsigned j=0;j<4*(r.arity+1);++j)corrupt(q+j);}else if(r.opcode==3||r.opcode==5||r.opcode==6){auto q=(r.offset+4)&~3u;for(unsigned j=0;j<4;++j)corrupt(q+j);}else if(r.opcode==2||r.opcode==8||r.opcode==13||r.opcode==46){auto q=(r.offset+2)&~1u;corrupt(q);corrupt(q+1);}}
    assert(calls==21);corrupt(0x2a5);assert(valid());assert(!lagi::validateE022Script(p.data(),p.size()-1));
    Functions kernel,overlay;for(const auto& b:lagi::e022Bindings)map(b.kernel?kernel:overlay,b.arity)[b.address]={fn};assert(lagi::validateE022Bindings(kernel,overlay));
    for(const auto& b:lagi::e022Bindings){auto k=kernel,o=overlay;map(b.kernel?k:o,b.arity).erase(b.address);assert(!lagi::validateE022Bindings(k,o));k=kernel;o=overlay;map(b.kernel?k:o,b.arity)[b.address]={};assert(!lagi::validateE022Bindings(k,o));if(!b.kernel){k=kernel;o=overlay;map(k,b.arity)[b.address]={fn};assert(!lagi::validateE022Bindings(k,o));}if(b.arity==1){k=kernel;k.m_oneArgPtr[b.address]={fn};assert(!lagi::validateE022Bindings(k,overlay));}}
    overlay.m_fourArg[1]={fn};assert(!lagi::validateE022Bindings(kernel,overlay));std::cout<<"E022 script operands and callback ABI contract: PASS\n";
}
