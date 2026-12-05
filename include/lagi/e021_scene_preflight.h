#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace lagi {
// Disc 1 E021 startup and reachable town-script records. This is a read-only
// preflight, not a second script interpreter or permission to enter the scene.
struct E021Bytes {
    const std::uint8_t* data{};std::size_t size{};
    std::uint32_t base{};
    bool span(std::uint32_t a,std::size_t n)const{
        return data && a>=base && a-base<=size && n<=size-(a-base);
    }
    unsigned byte(std::uint32_t a)const{return data[a-base];}
    unsigned word(std::uint32_t a)const{return byte(a)*256+byte(a+1);}
    std::uint32_t longword(std::uint32_t a)const{return (std::uint32_t(word(a))<<16)|word(a+2);}
    bool filename(std::uint32_t a,std::string& out)const{
        std::string name;
        for(unsigned i=0;i<32;++i){
            if(!span(a,1))return false;
            const auto c=byte(a++);
            if(!c){if(name.empty())return false;out=std::move(name);return true;}
            if(!((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='_'))return false;
            name.push_back(static_cast<char>(c));
        }
        return false;
    }
};
struct E021ScriptRecord {
    std::uint32_t address{},end{},target{};
    unsigned opcode{},arity{},operand{};
    std::array<std::uint32_t,3> arguments{};
};
struct E021ScenePlan {
    std::array<std::string,5> dramFiles;
    std::array<std::string,3> vdp2Files;
    std::string stream;
    std::uint32_t setup{},grid{},script{},sampleRateFP{},frameRate{},totalFrames{};
    unsigned channels{},bitDepth{};
    std::vector<E021ScriptRecord> records;
};
// Arity is part of the actual script ABI. Unknown callbacks must not be
// accepted merely because their addresses fall inside the overlay.
inline int e021CallArity(std::uint32_t target){
    switch(target){
    case 0x06057d54:case 0x06057294:case 0x06057d76:case 0x06057dec:
    case 0x060572a2:case 0x0603011e:case 0x06057db4:return 0;
    case 0x0600ccb4:case 0x0605c780:case 0x06057d2c:case 0x06058d08:
    case 0x0605c708:case 0x060581dc:case 0x06059258:case 0x0602c2ca:
    case 0x0605796e:case 0x0602c2be:return 1;
    case 0x060144c0:case 0x0605c4a0:return 2;
    case 0x06058d5c:return 3;
    default:return -1;
    }
}
inline bool decodeE021Script(const E021Bytes& prg,std::uint32_t entry,std::vector<E021ScriptRecord>& out){
    constexpr std::uint32_t begin=0x06054174,end=0x06054ba5;
    if(entry!=begin || !prg.span(begin,end-begin))return false;
    std::vector<E021ScriptRecord> records;
    std::array<std::uint8_t,end-begin> used{};
    std::vector<std::uint32_t> pending{entry};
    auto inside=[&](std::uint32_t a,std::size_t n){return a>=begin&&a<end&&n<=end-a;};
    auto align2=[](std::uint32_t a){return (a+1)&~1u;};
    auto align4=[](std::uint32_t a){return (a+3)&~3u;};
    while(!pending.empty()){
        const auto p=pending.back();pending.pop_back();
        if(!inside(p,1))return false;
        if(used[p-begin]==1)continue;
        if(used[p-begin] || records.size()>=512)return false;
        E021ScriptRecord r;r.address=p;r.opcode=prg.byte(p);auto q=p+1;
        bool fallthrough=true;
        switch(r.opcode){
        case 1:fallthrough=false;break;
        case 2:case 8:case 10:case 46:
            q=align2(q);if(!inside(q,2))return false;
            r.operand=prg.word(q);q+=2;break;
        case 3:case 5:case 6:
            q=align4(q);if(!inside(q,4))return false;
            r.target=prg.longword(q);q+=4;
            if(!inside(r.target,1))return false;
            pending.push_back(r.target);fallthrough=r.opcode!=3;break;
        case 7:
            if(!inside(q,1))return false;
            r.arity=prg.byte(q++);q=align4(q);
            if(r.arity>3||!inside(q,4*(r.arity+1)))return false;
            r.target=prg.longword(q);q+=4;
            if(e021CallArity(r.target)!=int(r.arity))return false;
            for(unsigned i=0;i<r.arity;++i){r.arguments[i]=prg.longword(q);q+=4;}
            break;
        case 25:case 26:case 32:break;
        default:return false;
        }
        if(q>end)return false;
        r.end=q;
        for(auto i=p;i<q;++i){if(used[i-begin])return false;used[i-begin]=i==p?1:2;}
        records.push_back(r);
        if(fallthrough)pending.push_back(q);
    }
    std::sort(records.begin(),records.end(),[](const auto& a,const auto& b){return a.address<b.address;});
    out=std::move(records);return true;
}
inline bool decodeE021Scene(const E021Bytes& prg,const E021Bytes& epk,std::size_t epkFileSize,E021ScenePlan& out){
    if(prg.base!=0x06054000||epk.base!=0||!prg.span(0x06054000,0x171)||!epk.span(0,24)||epkFileSize<24)return false;
    E021ScenePlan p;
    const auto files=prg.longword(0x06054124);
    p.setup=prg.longword(0x06054144);p.script=prg.longword(0x06054140);
    if(!prg.span(files,24)||prg.longword(files+20)!=0xffffffffu||!prg.span(p.setup,12)||prg.byte(p.setup)!=2)return false;
    for(unsigned i=0;i<p.dramFiles.size();++i)if(!prg.filename(prg.longword(files+4*i),p.dramFiles[i]))return false;
    p.grid=prg.longword(p.setup+4);const auto scripts=prg.longword(p.setup+8);
    if(!prg.span(p.grid,20)||prg.byte(p.grid)!=1||prg.byte(p.grid+1)!=1||
       !prg.span(scripts,4)||prg.longword(scripts)!=p.script)return false;
    const auto cells=prg.longword(p.grid+8);
    if(!prg.span(cells,4)||!prg.span(prg.longword(cells),16))return false;
    for(unsigned i=0;i<p.vdp2Files.size();++i){const auto literal=0x06054db8u+8*i;
        if(!prg.span(literal,4)||!prg.filename(prg.longword(literal),p.vdp2Files[i]))return false;}
    if(!decodeE021Script(prg,p.script,p.records))return false;
    unsigned streamCalls=0;
    for(const auto& r:p.records)if(r.opcode==7 && r.target==0x06057d2c){
        if(++streamCalls!=1||!prg.filename(r.arguments[0],p.stream))return false;
    }
    if(streamCalls!=1||epk.longword(0)!=24)return false;
    p.channels=epk.byte(4);p.bitDepth=epk.byte(5);p.sampleRateFP=epk.longword(8);p.frameRate=epk.longword(12);p.totalFrames=epk.longword(16);
    if(p.channels!=1||p.bitDepth!=16||p.sampleRateFP!=0x56220000||p.frameRate!=60||!p.totalFrames)return false;
    for(const auto& r:p.records)if(r.opcode==46 && r.operand>=p.totalFrames)return false;
    out=std::move(p);return true;
}
}
