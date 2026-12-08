#include "lagi/e022_grid_preflight.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>
struct Bytes {
    const std::vector<std::uint8_t>& data;std::uint32_t base;std::size_t size=data.size();
    bool span(unsigned a,std::size_t n)const{return a>=base&&a-base<=size&&n<=size-(a-base);}
    unsigned word(unsigned a)const{return unsigned(data.at(a-base))*256+data.at(a-base+1);}
    unsigned longword(unsigned a)const{return (word(a)<<16)|word(a+2);}
};
static std::vector<std::uint8_t> load(const char* name){std::ifstream f(name,std::ios::binary);assert(f);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){
    assert(argc==3);auto p=load(argv[1]),m=load(argv[2]);
    auto check=[&](bool expected){lagi::E022GridSummary s;s.targets=99;assert(lagi::preflightE022Grid(Bytes{p,0x06054000},Bytes{m,0},22688,s)==expected);assert(s.targets==(expected?7u:99u));};
    check(true);
    auto corrupt=[&](auto& v,unsigned at){v.at(at)^=0x80;check(false);v.at(at)^=0x80;};
    corrupt(p,0x9ff3);corrupt(p,0x9ffc);corrupt(p,0x9f90);corrupt(p,0x9f94);corrupt(p,0x9c80+0x40);corrupt(p,0x9ea0);corrupt(p,0x9f30);corrupt(m,4);corrupt(m,0x54+4);corrupt(m,0x54+12);
    m.pop_back();check(false);std::cout<<"E022 town grid and collision preflight: PASS\n";
}
