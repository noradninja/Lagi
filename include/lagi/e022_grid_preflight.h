#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace lagi {
struct E022GridSummary {unsigned placements{},billboards{},collisions{},targets{},renderVertices{},renderQuads{},collisionVertices{},collisionQuads{};};
// Check all native grid traversal lists, including billboards and collision
// meshes. This is a read-only admission check for the traced Disc 1 revision.
template<class Bytes>bool preflightE022Grid(const Bytes& p,const Bytes& m,std::size_t textureBytes,E022GridSummary& out){
    if(p.base!=0x06054000||p.size!=49208||!p.span(p.base,p.size)||m.base||m.size!=7676||!m.span(0,m.size)||textureBytes!=22688)return false;
    constexpr unsigned grid=0x0605dff0,cell=0x0605df80;
    if(p.longword(grid)!=0x01010000||p.longword(grid+4)!=0x100000||p.longword(grid+8)!=0x0605df98||
       p.longword(grid+12)!=7||p.longword(grid+16)!=0x0605df9c||p.longword(0x0605df98)!=cell||
       !p.span(0x0605df9c,84)||p.longword(cell)!=0x80000||p.longword(cell+4)||p.longword(cell+8)!=0x80000||
       p.longword(cell+12)!=0x0605dcc0||p.longword(cell+16)!=0x0605dea0||p.longword(cell+20)!=0x0605df30)return false;
    E022GridSummary s;s.targets=7;std::array<bool,16> seen{};
    auto mesh=[&](unsigned key,bool collision){
        if(!key||key%4||key>60||!m.span(key,4))return false;
        if(collision?!(key==44||key==48||key==56||key==60):!(key==4||key==8||key==16||key==20||key==24||key==28||key==32||key==36))return false;
        if(seen[key/4])return true;
        seen[key/4]=true;
        const auto a=m.longword(key);if(!a||!m.span(a,12))return false;
        const auto n=m.longword(a+4),v=m.longword(a+8);if(!n||n>64||!m.span(v,n*6))return false;
        unsigned q=a+12,count=0;
        for(;;){
            if(!m.span(q,8))return false;
            if(!(m.word(q)|m.word(q+2)|m.word(q+4)|m.word(q+6)))break;
            if(++count>64||!m.span(q,20))return false;
            for(unsigned k=0;k<4;++k)if(m.word(q+2*k)>=n)return false;
            const unsigned light=(m.word(q+8)>>8)&3,ctrl=m.word(q+10)&15,mode=(m.word(q+12)>>3)&7;
            constexpr unsigned extra[]={0,8,48,24};if(!m.span(q,20+extra[light]))return false;
            if(collision){if(light!=1||ctrl!=4||mode!=0)return false;}
            else{
                if((light!=2&&light!=3)||ctrl!=2||mode!=1)return false;
                const unsigned src=m.word(q+16)*8u,lut=m.word(q+14)*8u,size=m.word(q+18),w=((size>>8)&63)*8,h=size&255;
                if(!w||!h||src>textureBytes||w*h/2>textureBytes-src||lut>textureBytes||32>textureBytes-lut)return false;
            }
            q+=20+extra[light];
        }
        if(collision){s.collisionVertices+=n;s.collisionQuads+=count;}
        else{s.renderVertices+=n;s.renderQuads+=count;}return true;
    };
    for(unsigned i=0;i<20;++i){
        const auto row=0x0605dcc0+i*24,table=p.longword(row);
        if(i==19){if(table)return false;break;}
        if(table<0x0605dc88||table>0x0605dcb8||(table-0x0605dc88)%8||!p.span(table,8)||
           p.word(table+2)||p.word(table+4)||p.word(table+6)||!mesh(p.word(table),false))return false;
        ++s.placements;
    }
    for(unsigned i=0;i<9;++i){const auto key=p.longword(0x0605dea0+i*16);if(i==8){if(key)return false;break;}if(!mesh(key,false))return false;++s.billboards;}
    for(unsigned i=0;i<5;++i){const auto key=p.longword(0x0605df30+i*16);if(i==4){if(key)return false;break;}if(!mesh(key,true))return false;++s.collisions;}
    if(s.placements!=19||s.billboards!=8||s.collisions!=4||s.renderVertices!=128||s.renderQuads!=75||s.collisionVertices!=54||s.collisionQuads!=31)return false;
    out=s;return true;
}
}
