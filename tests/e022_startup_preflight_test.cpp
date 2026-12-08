#include "lagi/e022_startup_preflight.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>
int main(int argc,char** argv){
    assert(argc==3);
    std::ifstream in(argv[1],std::ios::binary);assert(in);
    std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(in),{}};
    auto size=[&](const char* name)->std::uint64_t{
        std::ifstream resource(std::string(argv[2])+"/"+name,std::ios::binary|std::ios::ate);
        return resource?static_cast<std::uint64_t>(resource.tellg()):0;
    };
    auto check=[&](bool expected){
        lagi::E022StartupPlan p;p.script=42;
        assert(lagi::preflightE022Startup(bytes.data(),bytes.size(),size,p)==expected);
        if(expected){assert(p.script==0x06054158&&p.cell==0x0605df80&&p.dragonLevel==1);}
        else assert(p.script==42);
    };
    check(true);
    auto corrupt=[&](std::size_t offset){bytes.at(offset)^=1;check(false);bytes.at(offset)^=1;};
    corrupt(0x68); // PC-relative table load
    corrupt(0x10b); // file table literal
    corrupt(0xb1); // dragon level
    corrupt(0x9c74); // file pointer
    corrupt(0xa014); // filename
    corrupt(0xa008); // setup kind
    corrupt(0x9ff4); // grid dimensions
    corrupt(0x18f); // camera angle pointer
    lagi::E022StartupPlan p;
    assert(!lagi::preflightE022Startup(bytes.data(),bytes.size(),[](const char*)->std::uint64_t{return 0;},p));
    bytes.pop_back();check(false);
    std::cout<<"E022 startup preflight and malformed-data rejection: PASS\n";
}
