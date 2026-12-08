#include "lagi/e022_live_header.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>
int main(int argc,char** argv){assert(argc==2);std::ifstream f(argv[1],std::ios::binary);assert(f);std::vector<std::uint8_t> data{std::istreambuf_iterator<char>(f),{}};
    using H=lagi::E022HeaderState;assert(lagi::checkE022Header(data.data(),24,23,data.size())==H::waiting);assert(lagi::checkE022Header(data.data(),24,24,data.size())==H::ready);
    for(unsigned i=0;i<24;++i){data[i]^=1;assert(lagi::checkE022Header(data.data(),24,24,data.size())==H::invalid);data[i]^=1;}
    unsigned packets=0,markers=0;std::uint64_t samples=0;
    for(unsigned at=24;at<data.size();){lagi::E022PacketView h{data.data(),data.size(),at,16};auto n=h.u32(0);assert(n>=16&&n<=data.size()-at);lagi::E022PacketView p{data.data(),data.size(),at,n};assert(lagi::validateE022Outer(p,at));++packets;if(p.u32(4)==1){markers+=p.u32(8)==0xffffffffu;samples+=(n-16)/2;}data[at+7]^=0x80;assert(!lagi::validateE022Outer(p,at));data[at+7]^=0x80;at+=n;}
    assert(packets==2257&&markers==4&&samples==856872);std::cout<<"E022 live header and outer packet admission: PASS\n";
}
