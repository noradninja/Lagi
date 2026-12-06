#include "lagi/e021_actor_admission.h"
#include <cassert>
#include <fstream>
#include <vector>
#include <iterator>
using namespace lagi;
struct Node{Node* m_0{};unsigned m4_vdp1Memory{},m6_size{};};
struct Alloc{Node* m4_nextNode{};Node m8_freeHead;};
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<unsigned char> b(std::istreambuf_iterator<char>(f),{});assert(b.size()==5850808);
    auto w=[&](unsigned p){return unsigned(b.at(p))*256+b.at(p+1);};auto l=[&](unsigned p){return (w(p)<<16)|w(p+2);};
    unsigned actors=0,morphs=0;
    for(unsigned p=24;p<b.size();){auto n=l(p),op=l(p+4),split=l(p+8);assert(n>=16&&n<=b.size()-p);
        if(op>=16&&op<32){auto e=op-16,h=w(p+12),pose=w(p+14);assert(e021ActorPacket(e,n,split,h,pose));++actors;if(e<2)++morphs;
            assert(!e021ActorPacket(15,n,split,h,pose)&&!e021ActorPacket(e,n-4,split,h,pose)&&!e021ActorPacket(e,n,split-4,h,pose)&&!e021ActorPacket(e,n,split,h+4,pose)&&!e021ActorPacket(e,n,split,h,pose+4));}
        p+=n;
    }
    assert(actors==17&&morphs==4);
    Alloc a;Node first{nullptr,0x3100,100},spare{};a.m8_freeHead.m_0=&first;
    assert(!e021CanAllocateTexture<Alloc>(nullptr,32)&&!e021CanAllocateTexture(&a,0));
    assert(e021CanAllocateTexture(&a,800)&&!e021CanAllocateTexture(&a,32));
    a.m4_nextNode=&spare;assert(e021CanAllocateTexture(&a,32)&&!e021CanAllocateTexture(&a,801));
    first.m4_vdp1Memory=0xfff0;assert(!e021CanAllocateTexture(&a,32));
    first.m4_vdp1Memory=0x1000;first.m6_size=1;first.m_0=&first;assert(!e021CanAllocateTexture(&a,32));
}
