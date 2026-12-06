#pragma once
#include <array>
#include <cstdint>
namespace lagi {
struct E021Binding {std::uint32_t address;unsigned arity;bool kernel;};
inline constexpr std::array<E021Binding,20> e021Bindings{{
    {0x06057d54,0,false},{0x06057294,0,false},{0x06057d76,0,false},{0x06057dec,0,false},
    {0x060572a2,0,false},{0x0603011e,0,true},{0x06057db4,0,false},
    {0x0600ccb4,1,true},{0x0605c780,1,false},{0x06057d2c,1,false},{0x06058d08,1,false},
    {0x0605c708,1,false},{0x060581dc,1,false},{0x06059258,1,false},{0x0602c2ca,1,true},
    {0x0605796e,1,false},{0x0602c2be,1,false},{0x060144c0,2,true},{0x0605c4a0,2,false},{0x06058d5c,3,false}
}};
template<class Map>bool e021Bound(const Map& map,std::uint32_t address){const auto i=map.find(address);return i!=map.end()&&i->second.func;}
// Match townScript.cpp's real kernel-first dispatch. In the one-argument
// case the resident pointer map also takes precedence over overlay functions.
template<class Functions,class Records>bool validateE021Bindings(const Functions& kernel,const Functions& overlay,const Records& records){
    if(overlay.m_zeroArg.size()!=6||overlay.m_oneArg.size()!=8||overlay.m_twoArg.size()!=1||overlay.m_threeArg.size()!=1||
       !overlay.m_oneArgPtr.empty()||!overlay.m_fourArg.empty())return false;
    std::array<bool,e021Bindings.size()> seen{};unsigned calls=0;
    for(const auto& r:records){
        if(r.opcode!=7)continue;
        ++calls;unsigned i=0;
        while(i<e021Bindings.size()&&(e021Bindings[i].address!=r.target||e021Bindings[i].arity!=r.arity))++i;
        if(i==e021Bindings.size())return false;
        seen[i]=true;const auto& b=e021Bindings[i];bool k=false,o=false,shadow=false;
        switch(b.arity){
        case 0:k=e021Bound(kernel.m_zeroArg,b.address);o=e021Bound(overlay.m_zeroArg,b.address);shadow=kernel.m_zeroArg.count(b.address);break;
        case 1:k=e021Bound(kernel.m_oneArg,b.address);o=e021Bound(overlay.m_oneArg,b.address);shadow=kernel.m_oneArg.count(b.address)||kernel.m_oneArgPtr.count(b.address);break;
        case 2:k=e021Bound(kernel.m_twoArg,b.address);o=e021Bound(overlay.m_twoArg,b.address);shadow=kernel.m_twoArg.count(b.address);break;
        case 3:k=e021Bound(kernel.m_threeArg,b.address);o=e021Bound(overlay.m_threeArg,b.address);shadow=kernel.m_threeArg.count(b.address);break;
        default:return false;
        }
        if(b.kernel?(!k||o):(!o||shadow))return false;
    }
    if(calls!=135)return false;
    for(bool used:seen)if(!used)return false;
    return true;
}
}
