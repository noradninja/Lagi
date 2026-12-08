#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
namespace lagi {
// Semantic manifest of the reachable original E022 script and the three
// intervening return records. Not a second interpreter or a playback script.
struct E022ScriptRecord {unsigned offset,end,opcode,arity;std::uint32_t target,a,b;};
inline constexpr E022ScriptRecord e022ScriptRecords[]={
    {0x158,0x160,6,0,0x06054169,0,0},{0x160,0x168,3,0,0x06054185,0,0},{0x168,0x169,1,0,0,0,0},
    {0x169,0x174,7,1,0x0600ccb4,0,0},{0x174,0x184,7,2,0x060144c0,0x100000,0x100000},{0x184,0x185,1,0,0,0,0},
    {0x185,0x194,7,2,0x0605bbb8,0x0605e048,0x0605e050},{0x194,0x1a0,7,1,0x0605be98,1,0},
    {0x1a0,0x1a1,32,0,0,0,0},{0x1a1,0x1a2,25,0,0,0,0},{0x1a2,0x1ac,7,1,0x06057444,0x060542a5,0},
    {0x1ac,0x1b8,7,1,0x060586b2,0x0605e044,0},{0x1b8,0x1bc,2,0,0,30,0},{0x1bc,0x1c8,7,1,0x06058420,0,0},
    {0x1c8,0x1d4,7,1,0x0605be20,60,0},{0x1d4,0x1dc,7,0,0x0605746c,0,0},{0x1dc,0x1e4,7,0,0x060569ac,0,0},
    {0x1e4,0x1e8,46,0,0,1545,0},{0x1e8,0x1f0,7,0,0x0605748e,0,0},{0x1f0,0x1f4,8,0,0,0,0},
    {0x1f4,0x1fc,5,0,0x06054208,0,0},{0x1fc,0x208,7,1,0x0602c2ca,0x65,0},
    {0x208,0x20c,46,0,0,3548,0},{0x20c,0x214,7,0,0x0605748e,0,0},{0x214,0x218,8,0,0,0,0},
    {0x218,0x220,5,0,0x0605422c,0,0},{0x220,0x22c,7,1,0x0602c2ca,0x66,0},
    {0x22c,0x230,46,0,0,3658,0},{0x230,0x238,7,0,0x0605748e,0,0},{0x238,0x23c,8,0,0,0,0},
    {0x23c,0x244,5,0,0x06054250,0,0},{0x244,0x250,7,1,0x0602c2ca,0x66,0},
    {0x250,0x258,6,0,0x06054261,0,0},{0x258,0x260,3,0,0x06054281,0,0},{0x260,0x261,1,0,0,0,0},
    {0x261,0x264,2,0,0,1,0},{0x264,0x26c,7,0,0x060574cc,0,0},{0x26c,0x270,13,0,0,30,0},
    {0x270,0x278,5,0,0x06054279,0,0},{0x278,0x279,1,0,0,0,0},{0x279,0x280,3,0,0x06054261,0,0},
    {0x280,0x281,1,0,0,0,0},{0x281,0x28c,7,1,0x0605be98,60,0},{0x28c,0x28d,32,0,0,0,0},
    {0x28d,0x294,7,0,0x06057504,0,0},{0x294,0x29c,7,0,0x060569ba,0,0},{0x29c,0x29d,26,0,0,0,0},
    {0x29d,0x2a4,7,0,0x0603011e,0,0},{0x2a4,0x2a5,1,0,0,0,0}
};
inline bool validateE022Script(const std::uint8_t* p,std::size_t n){
    if(!p||n!=49208||std::memcmp(p+0x2a5,"E022.EPK",9))return false;
    auto word=[&](unsigned a){return unsigned(p[a])*256u+p[a+1];};
    auto lng=[&](unsigned a){return (std::uint32_t(word(a))<<16)|word(a+2);};
    for(const auto& r:e022ScriptRecords){
        auto q=r.offset;if(p[q++]!=r.opcode)return false;
        switch(r.opcode){
        case 7:
            if(p[q++]!=r.arity)return false;
            q=(q+3)&~3u;if(lng(q)!=r.target)return false;q+=4;
            if(r.arity>0){if(lng(q)!=r.a)return false;q+=4;}
            if(r.arity>1){if(lng(q)!=r.b)return false;q+=4;}
            break;
        case 3:case 5:case 6:q=(q+3)&~3u;if(lng(q)!=r.target)return false;q+=4;break;
        case 2:case 8:case 13:case 46:q=(q+1)&~1u;if(word(q)!=r.a)return false;q+=2;break;
        default:break;
        }
        if(q!=r.end)return false;
    }
    return true;
}
struct E022Binding {std::uint32_t address;unsigned arity;bool kernel;};
inline constexpr std::array<E022Binding,16> e022Bindings{{
    {0x0603011e,0,true},{0x0600ccb4,1,true},{0x0602c2ca,1,true},{0x060144c0,2,true},
    {0x0605746c,0,false},{0x060569ac,0,false},{0x0605748e,0,false},{0x060574cc,0,false},{0x06057504,0,false},{0x060569ba,0,false},
    {0x0605be98,1,false},{0x06057444,1,false},{0x060586b2,1,false},{0x06058420,1,false},{0x0605be20,1,false},{0x0605bbb8,2,false}
}};
template<class Map>bool e022Bound(const Map& m,std::uint32_t a){auto i=m.find(a);return i!=m.end()&&i->second.func;}
// Match kernel-first and resident pointer-argument precedence. The resident
// terminateTown callback is NOT safe without an E022-specific intercept.
// Validation establishes ABI completeness, not permission to execute.
template<class F>bool validateE022Bindings(const F& kernel,const F& overlay){
    if(overlay.m_zeroArg.size()!=6||overlay.m_oneArg.size()!=5||overlay.m_twoArg.size()!=1||
       !overlay.m_oneArgPtr.empty()||!overlay.m_threeArg.empty()||!overlay.m_fourArg.empty())return false;
    for(const auto& b:e022Bindings){
        bool k=false,o=false,shadow=false;
        switch(b.arity){
        case 0:k=e022Bound(kernel.m_zeroArg,b.address);o=e022Bound(overlay.m_zeroArg,b.address);shadow=kernel.m_zeroArg.count(b.address);break;
        case 1:k=e022Bound(kernel.m_oneArg,b.address);o=e022Bound(overlay.m_oneArg,b.address);shadow=kernel.m_oneArg.count(b.address)||kernel.m_oneArgPtr.count(b.address);break;
        case 2:k=e022Bound(kernel.m_twoArg,b.address);o=e022Bound(overlay.m_twoArg,b.address);shadow=kernel.m_twoArg.count(b.address);break;
        default:return false;
        }
        if(b.kernel?(!k||o||(b.arity==1&&kernel.m_oneArgPtr.count(b.address))):(!o||shadow))return false;
    }
    return true;
}
}
