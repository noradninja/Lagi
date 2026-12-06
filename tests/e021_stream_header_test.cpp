#include "lagi/e021_stream_header.h"
#include <array>
#include <cassert>
#include <fstream>
using H=lagi::E021HeaderState;
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary|std::ios::ate);assert(f&&f.tellg()==5850808);f.seekg(0);
    std::array<std::uint8_t,24> header{};f.read(reinterpret_cast<char*>(header.data()),header.size());assert(f);
    auto check=[&](std::size_t n){return lagi::checkE021StreamHeader(header.data(),header.size(),n,5850808);};
    for(unsigned n=0;n<24;++n)assert(check(n)==H::Waiting);
    assert(check(24)==H::Ready&&check(2048)==H::Ready);
    for(unsigned i=0;i<24;++i){header[i]^=1;assert(check(24)==H::Invalid);header[i]^=1;}
    assert(lagi::checkE021StreamHeader(nullptr,24,24,5850808)==H::Invalid);
    assert(lagi::checkE021StreamHeader(header.data(),23,24,5850808)==H::Invalid);
    assert(lagi::checkE021StreamHeader(header.data(),24,24,5850804)==H::Invalid);
}
