#include "lagi/e021_audio_startup.h"
#include <array>
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
using namespace lagi;
static std::vector<unsigned char> read(const char* path){std::ifstream f(path,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
int main(int argc,char** argv){
    assert(argc==3);const auto prg=read(argv[1]),main=read(argv[2]);
    auto word=[](const auto& b,unsigned base,unsigned a){auto i=a-base;return unsigned(b.at(i))*256+b.at(i+1);};
    auto lng=[&](const auto& b,unsigned base,unsigned a){return (word(b,base,a)<<16)|word(b,base,a+2);};
    constexpr unsigned p=0x06054000,m=0x06006000;
    assert(lng(prg,p,0x06054100)==0x0602b6a8&&lng(prg,p,0x06054104)==0x0602b400&&lng(prg,p,0x06054108)==0x0602c05c&&lng(prg,p,0x0605410c)==0x0602c166);
    assert(word(prg,p,0x0605401a)==0x880a&&word(prg,p,0x06054024)==0xe4ff&&word(prg,p,0x0605402c)==0xe40a&&word(prg,p,0x06054032)==0xe464);
    assert(word(main,m,0x0602c190)==0x68a&&word(main,m,0x0602c192)==0x68e&&word(main,m,0x0602c14e)==0xe501&&word(main,m,0x0602c17a)==0xe27f);
    std::vector<std::array<int,2>> loads;
    for(int selected=-1;selected<80;++selected){loads.clear();prepareE021AudioBanks(selected,[&](int seq,int mode){loads.push_back({seq,mode});});if(selected==10)assert(loads.empty());else assert((loads==std::vector<std::array<int,2>>{{-1,0},{10,0}}));}
    int active=-1;unsigned plays=0,attempts=0;auto find=[&](int id){assert(id==100);return active;};
    auto play=[&](int id,int bank,int vol,int arg){assert(id==100&&bank==1&&vol==127&&!arg);++plays;active=3;};
    assert(!startE021AudioSound(false,find,play)&&!plays);assert(startE021AudioSound(true,find,play)&&plays==1);assert(startE021AudioSound(true,find,play)&&plays==1);
    using P=E021AudioPhase;
    auto reject=[&]{++attempts;return false;};auto queue=[&]{++attempts;return true;};
    for(int i=0;i<100;++i)assert(e021StartupStep(P::Preparing,true,queue)==E021StartupStep::Wait);
    assert(e021StartupStep(P::Failed,true,queue)==E021StartupStep::Fault&&!attempts);
    assert(e021StartupStep(P::Ready,false,queue)==E021StartupStep::Fault&&!attempts);
    for(int i=0;i<100;++i)assert(e021StartupStep(P::Ready,true,reject)==E021StartupStep::Wait);
    assert(e021StartupStep(P::Ready,true,queue)==E021StartupStep::Wait&&attempts==101);
    for(int i=0;i<100;++i)assert(e021StartupStep(P::Starting,true,queue)==E021StartupStep::Wait);
    assert(e021StartupStep(P::Started,true,queue)==E021StartupStep::Finish&&attempts==101);
}
