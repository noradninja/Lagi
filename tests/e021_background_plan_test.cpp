#include "lagi/e021_background_plan.h"
#include <cassert>
#include <fstream>
#include <iterator>
using namespace lagi;
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>(f),{});
    constexpr unsigned base=0x06054000;
    auto decode=[&](E021BackgroundPlan& p){return decodeE021Background({bytes.data(),bytes.size(),base},p);};
    E021BackgroundPlan p;assert(decode(p));
    assert(p.palettes[0].source==0x06061db0&&p.palettes[0].destination==0xa00&&p.palettes[0].length==0x200);
    assert(p.palettes[1].source==0x06061bb0&&p.palettes[1].destination==0xc00&&p.palettes[1].length==0x200);
    assert(p.palettes[2].source==0x06062bb0&&p.palettes[2].destination==0x80&&p.palettes[2].length==0x20);
    assert(p.files[0].name=="EVT021.SCB"&&p.files[0].destination==0x40000);
    assert(p.files[1].name=="EVT021.PNB"&&p.files[1].destination==0x60000);
    assert(p.files[2].name=="SPACE.PNB"&&p.files[2].destination==0x64000);
    assert(p.config[0].size()==8&&p.config[1].size()==2&&p.config[2].size()==2&&p.config[3].size()==1);
    assert(p.config[0][4].type==27&&p.config[0][4].value==2);
    assert(p.config[1][0].type==31&&p.config[1][0].value==1&&p.config[2][1].type==13&&p.config[2][1].value==1);
    assert(p.config[3][0].type==44&&p.config[3][0].value==1);
    assert(p.maps[0][0]==0x60000&&p.maps[1][0]==0x60800);
    for(unsigned i=1;i<16;++i)assert(p.maps[0][i]==0x64000&&p.maps[1][i]==0x64000);
    assert((p.priorities==std::array<std::uint16_t,7>{0x304,0x407,0x404,0x404,0x600,0x700,3}));
    assert(p.scale==0x8e14&&p.cycleA0==0x310f754f&&p.lineColor==0x15200&&p.backColor==0x15300&&p.ramctlLow==0xb4&&p.overPattern==0x5000);
    auto reject=[&](unsigned address,std::uint8_t value){auto& b=bytes.at(address-base);auto old=b;b=value;E021BackgroundPlan copy=p;assert(!decode(copy));assert(copy.scale==p.scale&&copy.files[0].name==p.files[0].name);b=old;};
    reject(0x06054d80,0xff);reject(0x06054d84,0xff);reject(0x06054db4,0xff);reject(0x06054db8,0xff);
    reject(0x06054d98,0xff);reject(0x06062c53,0xff);reject(0x06062c90,1);reject(0x06054dd8,0xff);reject(0x06062bd3,1);
    reject(0x06054e04,0xff);reject(0x06054e0c,0xff);reject(0x06054d5e,1);
}
