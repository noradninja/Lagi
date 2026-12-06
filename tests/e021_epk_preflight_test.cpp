#include "lagi/e021_epk_preflight.h"
#include <cassert>
#include <fstream>
#include <iterator>
using namespace lagi;
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>(f),{});
    std::size_t maxRead=0;unsigned reads=0;
    auto read=[&](std::uint64_t at,void* dst,std::size_t n){++reads;maxRead=std::max(maxRead,n);if(at>bytes.size()||n>bytes.size()-at)return false;std::memcpy(dst,bytes.data()+at,n);return true;};
    E021EpkSummary p;assert(preflightE021Epk(bytes.size(),read,p));
    assert(p.packets==3714&&p.commands==23679&&p.frames==6898&&p.pcmFrames==690074&&p.maxPacket==41116&&p.poseUpdates==16744);
    assert(reads==1+2*p.packets&&maxRead==41100);
    auto reject=[&](unsigned at,std::uint8_t value){auto old=bytes.at(at);bytes[at]=value;auto copy=p;assert(!preflightE021Epk(bytes.size(),read,copy)&&copy.packets==p.packets);bytes[at]=old;};
    reject(5,8);reject(24,0xff);reject(31,3);reject(43,5); // header/font
    reject(0x2bc+8,0xff);reject(0x2bc+12,0xff);reject(0x2bc+16+4,0xff); // actor extent/key/hierarchy
    E021Bytes b{bytes.data(),bytes.size(),0};unsigned frame=0,audio=0;
    for(unsigned at=24;at<bytes.size();at+=b.longword(at)){if(b.longword(at+4)==0&&!frame)frame=at;if(b.longword(at+4)==1&&!audio)audio=at;}
    assert(frame&&audio);reject(frame+11,3);reject(frame+16,0xff);reject(frame+23,0xff);reject(audio+4,0xff);
    assert(!preflightE021Epk(bytes.size()-1,read,p));
    assert(!preflightE021Epk(bytes.size(),[&](auto at,auto dst,auto n){return at<1000&&read(at,dst,n);},p));
}
