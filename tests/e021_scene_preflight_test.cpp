#include "lagi/e021_scene_preflight.h"
#include <cassert>
#include <fstream>
#include <iterator>
using namespace lagi;
using Bytes=std::vector<std::uint8_t>;
static Bytes read(const char* name){std::ifstream f(name,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){
    assert(argc==3);auto prg=read(argv[1]),epk=read(argv[2]);
    constexpr std::uint32_t base=0x06054000;
    auto decode=[&](E021ScenePlan& p){return decodeE021Scene({prg.data(),prg.size(),base},{epk.data(),epk.size(),0},epk.size(),p);};
    E021ScenePlan plan;assert(decode(plan));
    assert((plan.dramFiles==std::array<std::string,5>{"COMMON3.MCB","COMMON3.CGB","EVT021MP.MCB","EVT021MP.CGB","DRAGONM1.MCB"}));
    assert((plan.vdp2Files==std::array<std::string,3>{"EVT021.SCB","EVT021.PNB","SPACE.PNB"}));
    assert(plan.stream=="E021.EPK"&&plan.setup==0x0605e7bc&&plan.grid==0x0605e7a4&&plan.script==0x06054174);
    assert(plan.channels==1&&plan.bitDepth==16&&plan.sampleRateFP==0x56220000&&plan.frameRate==60&&plan.totalFrames==6900);
    assert(plan.records.size()==296);
    unsigned calls=0,waits=0,ends=0,branches=0,subcalls=0;
    std::vector<unsigned> lateWaits;
    for(const auto& r:plan.records){
        calls+=r.opcode==7;waits+=r.opcode==46;ends+=r.opcode==1;branches+=r.opcode==3||r.opcode==5;subcalls+=r.opcode==6;
        if(r.opcode==46&&r.operand>=6600)lateWaits.push_back(r.operand);
        if(r.address==0x06054b7d)assert(r.target==0x0603011e);
        if(r.address==0x06054b4c)assert(r.opcode==6&&r.target==0x06054b85);
    }
    assert(calls==135&&waits==84&&ends==2&&branches==35&&subcalls==1&&(lateWaits==std::vector<unsigned>{6630}));
    auto reject=[&]{E021ScenePlan unchanged=plan;assert(!decode(unchanged));assert(unchanged.stream==plan.stream&&unchanged.records.size()==plan.records.size());};
    auto corrupt=[&](std::uint32_t a,std::uint8_t v){auto& b=prg.at(a-base);auto old=b;b=v;reject();b=old;};
    corrupt(0x06054124,0xff); // resource table pointer
    corrupt(0x0605e570,0); // missing table terminator
    corrupt(0x0605e7c8,'/'); // invalid filename
    corrupt(0x06054144,0xff); // setup pointer
    corrupt(0x0605e7bc,0); // invalid setup
    corrupt(0x0605e7a4,2); // invalid grid dimensions
    corrupt(0x0605e7ac,0xff); // cell pointer
    corrupt(0x06054db8,0xff); // background filename
    corrupt(0x06054174,0xff); // invalid opcode
    corrupt(0x06054175,4); // unsupported arity
    corrupt(0x06054178,0xff); // unknown native target
    corrupt(0x06054197,0x75); // jump into arguments
    corrupt(0x060541bd,0xff); // invalid EPK name pointer
    corrupt(0x06054b30+2,0xff); // wait outside stream duration
    epk[5]=8;reject();epk[5]=16;
    epk[15]=0;reject();epk[15]=60;
    epk[16]=0xff; // large duration is not by itself malformed
    epk[16]=0;epk[18]=0;epk[19]=1;reject();
    assert(!decodeE021Scene({prg.data(),16,base},{epk.data(),24,0},24,plan));
}
