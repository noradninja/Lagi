#include "lagi/e021_stream_boundary.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <cstring>
#include <vector>
using namespace lagi;
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<std::uint8_t> b(std::istreambuf_iterator<char>(f),{});
    auto word=[&](unsigned at){return (std::uint32_t(b.at(at))<<24)|(std::uint32_t(b.at(at+1))<<16)|(std::uint32_t(b.at(at+2))<<8)|b.at(at+3);};
    unsigned frame=0,frontier=0,subtitles=0,unterminated=0,blocked=0;
    for(unsigned at=24;at<b.size();){
        const unsigned n=word(at),op=word(at+4);assert(n>=16&&n<=b.size()-at);
        if(op==0){
            // Stall exactly at the command frontier before publishing the
            // next frame packet, then allow its two authored source frames.
            assert(frame==frontier);
            for(unsigned delay=0;delay<3;++delay){assert(!e021ClockMayAdvance(frame,frontier,at,b.size(),6900));++blocked;}
            frontier+=word(at+8);assert(e021ClockMayAdvance(frame,frontier,at+n,b.size(),6900));frame+=2;
            for(unsigned q=at+16;q<at+n;){
                auto len=word(q),type=word(q+4);assert(len>=8&&len<=at+n-q);
                if(type==1){
                    ++subtitles;const auto* payload=b.data()+q+8;auto size=len-8;
                    auto* nul=static_cast<const std::uint8_t*>(std::memchr(payload,0,size));
                    unterminated+=!nul;E021Subtitle out{};assert(copyE021Subtitle(payload,size,out));
                    assert(std::strlen(out.data())==(nul?std::size_t(nul-payload):size)&&std::memcmp(out.data(),payload,size)==0&&out[size]==0);
                }
                q+=len;
            }
        }
        at+=n;
    }
    assert(frame==6898&&frontier==6898&&blocked==10347&&subtitles==13&&unterminated==3);
    assert(!e021ClockMayAdvance(frame,frontier,b.size()-1,b.size(),6900));assert(e021ClockMayAdvance(frame,frontier,b.size(),b.size(),6900));
    assert(!e021ClockMayAdvance(6900,frontier,b.size(),b.size(),6900));assert(!e021ClockMayAdvance(1,2,100,b.size(),6900));
    assert(!e021ClockMayAdvance(0,6900,100,b.size(),6900));assert(!e021ClockMayAdvance(0,2,b.size()+1,b.size(),6900));
    E021Subtitle out{};out[0]='X';const std::uint8_t bad[]={0xff};assert(!copyE021Subtitle(nullptr,1,out)&&!copyE021Subtitle(bad,1,out)&&!copyE021Subtitle(bad,249,out)&&out[0]=='X');
}
