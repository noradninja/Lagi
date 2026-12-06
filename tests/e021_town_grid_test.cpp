#include "lagi/e021_town_grid.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
using namespace lagi;
struct Bytes {
    std::vector<std::uint8_t> data;std::uint32_t base;std::size_t size;
    bool span(unsigned a,std::size_t n)const{return a>=base&&a-base<=size&&n<=size-(a-base);}
    unsigned byte(unsigned a)const{return data.at(a-base);}
    unsigned word(unsigned a)const{return byte(a)*256+byte(a+1);}
    unsigned longword(unsigned a)const{return (word(a)<<16)|word(a+2);}
    bool filename(unsigned a,std::string& out)const{out.clear();for(unsigned i=0;i<32;++i){if(!span(a+i,1))return false;auto c=byte(a+i);if(!c)return !out.empty();out.push_back(char(c));}return false;}
};
static Bytes read(const std::string& path,unsigned base){std::ifstream f(path,std::ios::binary);std::vector<std::uint8_t> b(std::istreambuf_iterator<char>(f),{});auto n=b.size();return {std::move(b),base,n};}
int main(int argc,char** argv){
    assert(argc==2);std::string dir=std::string(argv[1])+"/";
    auto prg=read(dir+"TWN_E021.PRG",0x06054000),mcb=read(dir+"EVT021MP.MCB",0);
    unsigned size=read(dir+"EVT021MP.CGB",0).size;unsigned reads=0;std::string missing;
    auto fileSize=[&](const char* name,unsigned& n){++reads;if(missing==name)return false;std::ifstream f(dir+name,std::ios::binary|std::ios::ate);if(!f)return false;n=unsigned(f.tellg());return true;};
    assert(preflightE021Dram(prg,fileSize)&&reads==5);
    for(const auto* name:e021DramNames){missing=name;assert(!preflightE021Dram(prg,fileSize));}missing.clear();
    E021TownGrid p;auto grid=[&]{return preflightE021TownGrid(prg,mcb,size,p);};assert(grid());
    assert(p.setup==0x0605e7bc&&p.grid==0x0605e7a4&&p.cell==0x0605e788&&p.slot==2&&p.script==0x06054174);
    assert(p.placements==19&&p.uniqueMeshes==6&&p.vertices==116&&p.quads==88);
    auto corrupt=[&](Bytes& b,unsigned a,unsigned v){auto& x=b.data.at(a-b.base);auto old=x;x=std::uint8_t(v);assert(!grid()&&p.placements==19);x=old;};
    corrupt(prg,0x0605e7bc,4);corrupt(prg,0x0605e7a4,2);corrupt(prg,0x0605e7a8,1);corrupt(prg,0x0605e7b0,1);corrupt(prg,0x0605e7a0,0xff);
    corrupt(prg,0x0605e79c,1);corrupt(prg,0x0605e794,0xff);corrupt(prg,0x0605e5a8,0xff);corrupt(prg,0x0605e578+2,1);corrupt(prg,0x0605e770,1);
    corrupt(mcb,12,0xff);corrupt(mcb,0x32c+4,0xff);corrupt(mcb,0x32c+8,0xff);corrupt(mcb,0x32c+12,0xff);corrupt(mcb,0x32c+20,0);corrupt(mcb,0x32c+28,0xff);
    --size;assert(!grid());++size;assert(grid());
    auto old=prg.data.at(0x0605e570-prg.base);prg.data[0x0605e570-prg.base]=0;assert(!preflightE021Dram(prg,fileSize));prg.data[0x0605e570-prg.base]=old;
    assert(!preflightE021Dram(prg,[&](const char* name,unsigned& n){return fileSize(name,n)&&++n;}));
}
