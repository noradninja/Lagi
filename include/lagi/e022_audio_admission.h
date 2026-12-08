#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
namespace lagi {
// Disc 1 COMMON.DAT bank 0x45. Validate metadata and files before enqueuing
// the bank request; the existing sound loader consumes the original table.
struct E022AudioFile {const char* name;std::uint32_t size,ptr,destination,flags;};
inline constexpr std::array<E022AudioFile,13> e022AudioFiles{{
    {"E22SE.SEQ",78,0x216148,0x25a52500,8},
    {"E22SE.BIN",25634,0x216154,0x25a64100,8},
    {"CAMPBGM.SEQ",6866,0x21609c,0x25a1f500,4},
    {"CAMPBGM.BIN",147740,0x2160a8,0x25a23500,4},
    {"CAMPDSP.EXB",1344,0x2160b4,0x25a53500,0},
    {nullptr,0,0,0,0},
    {"E74SE.BIN",58946,0x216160,0x25a58100,8},
    {"E74SE.SEQ",164,0x21616c,0x25a45700,8},
    {"E78BGM.SEQ",3824,0x216178,0x25a19500,4},
    {"E78BGM.BIN",161072,0x216184,0x25a1b500,4},
    {"E78DSP.EXB",1344,0x216190,0x25a47700,0},
    {nullptr,0,0,0,0},
    {"E78SE.BIN",130882,0x21619c,0x25a58100,8}
}};
template<class Size>bool preflightE022Audio(const std::uint8_t* bytes,std::size_t count,Size fileSize){
    constexpr unsigned base=0x200000;
    if(!bytes||count!=134788)return false;
    auto read=[&](unsigned ea){const auto* p=bytes+ea-base;return (std::uint32_t(p[0])<<24)|(std::uint32_t(p[1])<<16)|(std::uint32_t(p[2])<<8)|p[3];};
    if(read(0x215728)!=0x215158||read(0x21572c)!=0x213c7c||read(0x215730)!=3||read(0x215734)!=0x0d000000)return false;
    for(unsigned i=0;i<e022AudioFiles.size();++i){
        const auto& f=e022AudioFiles[i];auto ea=0x215158+12*i;
        if(read(ea)!=f.ptr||read(ea+4)!=f.destination||read(ea+8)!=f.flags)return false;
        if(f.name){const auto n=std::strlen(f.name)+1;
            if(f.ptr<base||f.ptr-base>count||n>count-(f.ptr-base)||std::memcmp(bytes+f.ptr-base,f.name,n)||fileSize(f.name)!=f.size)return false;
        }
    }
    return read(0x213c7c)==0x02000100&&read(0x213c80)==0x03000004&&read(0x213c84)==0x03010004;
}
}
