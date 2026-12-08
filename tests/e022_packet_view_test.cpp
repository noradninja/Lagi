#include "lagi/e022_packet_view.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);assert(f);
    std::vector<std::uint8_t> data{std::istreambuf_iterator<char>(f),{}};
    unsigned frames=0,commands=0;std::vector<std::uint8_t> ring(1024);
    for(std::size_t p=24;p<data.size();){
        lagi::E022PacketView h{data.data(),data.size(),p,16};auto n=h.u32(0),op=h.u32(4);assert(n>=16&&n<=data.size()-p);
        if(op==0){
            lagi::E022FramePlan expected;assert(lagi::decodeE022Frame({data.data(),data.size(),p,n},expected));++frames;commands+=expected.count;
            // Exercise representative ring cursors, including wrapped
            // header and nested payload boundaries, without changing bytes.
            for(unsigned cursor:{0u,1u,112u,511u,1013u,1020u,1023u}){
                for(unsigned i=0;i<n;++i)ring[(cursor+i)%ring.size()]=data[p+i];
                lagi::E022PacketView view{ring.data(),ring.size(),cursor,n};lagi::E022FramePlan got;
                assert(lagi::decodeE022Frame(view,got)&&got.count==expected.count);
                for(unsigned j=0;j<got.count;++j){const auto& c=got.commands[j];const auto& e=expected.commands[j];assert(c.offset==e.offset&&c.opcode==e.opcode&&c.length==e.length);std::array<std::uint8_t,392> bytes{};assert(view.copy(c.offset,bytes.data(),c.length));assert(std::equal(bytes.begin(),bytes.begin()+c.length,data.begin()+p+c.offset));}
                assert(!view.copy(n,ring.data(),1));
            }
            if(frames==1){
                auto copy=std::vector<std::uint8_t>(data.begin()+p,data.begin()+p+n);auto check=[&]{lagi::E022FramePlan out;out.count=99;assert(!lagi::decodeE022Frame({copy.data(),copy.size(),0,copy.size()},out)&&out.count==99);};
                for(unsigned off:{3u,7u,11u,15u,19u,23u}){copy[off]^=1;check();copy[off]^=1;}
                for(unsigned j=0;j<expected.count;++j){auto off=expected.commands[j].offset+7;copy[off]^=0x80;check();copy[off]^=0x80;}
                copy.pop_back();check();
            }
        }
        p+=n;
    }
    assert(frames==1944&&commands==9752);
    assert(!lagi::e022ClockMayAdvance(0,0,24,0));assert(lagi::e022ClockMayAdvance(0,2,1000,0));assert(!lagi::e022ClockMayAdvance(2,2,1000,0));assert(!lagi::e022ClockMayAdvance(3888,3888,3500208,1));assert(lagi::e022ClockMayAdvance(3888,3888,3500208,0));assert(!lagi::e022ClockMayAdvance(3890,3888,3500208,0));
    std::cout<<"E022 frame packet ring validation: PASS ("<<frames<<" frames, "<<commands<<" commands)\n";
}
