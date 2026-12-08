#include "lagi/e022_audio_admission.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>
int main(int argc,char** argv){
    assert(argc==2);const std::string dir=std::string(argv[1])+"/";
    std::ifstream f(dir+"COMMON.DAT",std::ios::binary);assert(f);
    std::vector<std::uint8_t> p{std::istreambuf_iterator<char>(f),{}};
    std::string missing;
    auto size=[&](const char* name)->std::uint64_t{if(missing==name)return 0;std::ifstream in(dir+name,std::ios::binary|std::ios::ate);return in?static_cast<std::uint64_t>(in.tellg()):0;};
    auto check=[&](bool valid){assert(lagi::preflightE022Audio(p.data(),p.size(),size)==valid);};
    check(true);
    for(const auto& file:lagi::e022AudioFiles)if(file.name){missing=file.name;check(false);}
    missing.clear();
    for(unsigned i=0;i<16;++i){p[0x15728+i]^=1;check(false);p[0x15728+i]^=1;}
    for(unsigned i=0;i<13*12;++i){p[0x15158+i]^=1;check(false);p[0x15158+i]^=1;}
    for(unsigned i=0;i<12;++i){p[0x13c7c+i]^=1;check(false);p[0x13c7c+i]^=1;}
    p.pop_back();check(false);std::cout<<"E022 mounted audio bank admission: PASS\n";
}
