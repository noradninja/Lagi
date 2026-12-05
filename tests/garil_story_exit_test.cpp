#include "lagi/garil_story_exit.h"
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
using namespace lagi;
using Bytes=std::vector<std::uint8_t>;
static Bytes read(const char* path){std::ifstream f(path,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
static unsigned word(const Bytes& b,unsigned o){return unsigned(b.at(o))*256+b.at(o+1);}
static unsigned longword(const Bytes& b,unsigned o){return (word(b,o)<<16)|word(b,o+2);}
int main(int argc,char** argv){
    assert(argc==3);auto main=read(argv[1]),common=read(argv[2]);
    constexpr unsigned m=0x06006000,c=0x00200000;
    assert(word(main,0x06027aa4-m)==0x0023);
    assert(0x06027aa8+word(main,0x06027aac-m+2*(garilStoryBattleStatus-1))==0x06027caa);
    assert(longword(main,0x06027d5c-m)==0x0604a403);
    assert(longword(main,0x06027d24-m)==0x06042f14);
    assert(main.at(0x06042f14-m)==0x80);
    assert(garilStoryModuleBit==(0x0604a403-0x0604a3f8)*8);
    assert(word(main,0x06027cb4-m)==0x2300&&word(main,0x06027cb8-m)==0xe40c);
    assert(longword(main,0x060283ac-m)==0x06027110);
    assert(word(common,0x00212eac-c+2*garilStoryBattleStatus)==0x0401);
    assert(word(common,0x00212f96-c+2)==0x0111);
    assert(word(common,0x00212eac-c+2*garilStoryTownStatus)==0x0116);
    auto row=word(common,0x002166e4-c+2*0x16);assert(row==0x0900);
    auto name=longword(common,0x002165d8-c+16*(row>>8));
    assert(std::string(reinterpret_cast<const char*>(common.data()+name-c))=="TWN_E021.PRG");
    unsigned checks=0;
    for(unsigned current:{0u,9u,11u,12u,0x56u})for(unsigned next:{0u,12u,0x49u,0x4fu})
    for(bool manager:{false,true})for(bool module:{false,true})for(int result=-1;result<=4;++result)for(bool receipt:{false,true}){
        auto decision=garilStoryExitDecision(current,next,manager,module,result,receipt);
        if(current!=11)assert(decision==GarilStoryExit::Unrelated);
        else if(next==12)assert(decision==GarilStoryExit::PendingTown);
        else if(next||!manager||!module)assert(decision==GarilStoryExit::Wait);
        else if(result==2)assert(decision==GarilStoryExit::Defeat);
        else if(result==0&&receipt)assert(decision==GarilStoryExit::Victory);
        else assert(decision==GarilStoryExit::Wait);
        ++checks;
    }
    assert(checks==960);
}
