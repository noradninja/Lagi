#include "lagi/garil_boss_growth_followup.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
using Bytes=std::vector<std::uint8_t>;
static Bytes read(const char* p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
static void put(Bytes& b,unsigned offset,unsigned v){for(unsigned i=0;i<4;++i)b.at(offset+i)=std::uint8_t(v>>(24-8*i));}
int main(int argc,char** argv){
    assert(argc==3);auto battle=read(argv[1]),common=read(argv[2]);
    auto decode=[](const Bytes& b,const Bytes& c,lagi::GrowthFollowupData& d){return lagi::decodeGrowthFollowup({b.data(),b.size(),0x06054000},{c.data(),c.size(),0x00200000},d);};
    lagi::GrowthFollowupData d;assert(decode(battle,common,d));
    constexpr unsigned xs[]={13,18,13},ys[]={6,8,13},palettes[]={13,12,13};
    const char* text[]={"TYPE SELECT ability","activated","BERSERK"};
    for(unsigned i=0;i<3;++i){const auto& t=d.text[i];assert(t.x==xs[i]&&t.y==ys[i]&&t.palette==palettes[i]&&t.value==text[i]);}
    constexpr unsigned ids[]={0xb2,0x9a,0xae,0xb0,0xaf},icons[]={1,2,1,2,2};
    const char* names[]={"Healing Wing","Assault Wing","Berserker Wing","Swift Wing","Protection Wing"};
    for(unsigned i=0;i<5;++i){const auto& item=d.items[i];assert(item.id==ids[i]&&item.x==21&&item.y==13+2*i&&item.icon==icons[i]&&item.palette==12&&item.name==names[i]);}
    unsigned calls=0;
    lagi::drawGrowthFollowup(d,[&](unsigned x,unsigned y,unsigned p,const char* s){
        if(calls<3){assert(x==xs[calls]&&y==ys[calls]&&p==palettes[calls]&&std::string(s)==text[calls]);}
        else {assert(calls%2==0);auto i=(calls-4)/2;assert(x==23&&y==13+2*i&&p==12&&std::string(s)==names[i]);}++calls;
    },[&](unsigned x,unsigned y,unsigned icon){assert(calls>=3&&calls%2==1);auto i=(calls-3)/2;assert(x==21&&y==13+2*i&&icon==icons[i]);++calls;});
    assert(calls==13);
    auto reject=[&](const Bytes& b,const Bytes& c){assert(!decode(b,c,d));assert(d.items[4].name==names[4]&&d.text[0].value==text[0]);};
    auto bad=battle;put(bad,0x060aba80-0x06054000,44);reject(bad,common);
    bad=battle;put(bad,0x060aba8c-0x06054000,0xffffffff);reject(bad,common);
    bad=battle;put(bad,0x060abb38-0x06054000,10);reject(bad,common);
    bad=battle;bad[0x060a96cc-0x06054000]=0xff;reject(bad,common);
    bad=common;put(bad,0xc3f4+12*ids[0]+4,0xffffffff);reject(battle,bad);
    bad=common;bad[0xc3f4+12*ids[0]+1]=10;reject(battle,bad);
    bad=common;put(bad,0x10e70,16);reject(battle,bad);
    bad=common;put(bad,0x16e58+4,10);reject(battle,bad);
    bad=common;bad.resize(0x16e58);reject(battle,bad);
    bad=battle;bad.resize(0x060abb30-0x06054000);reject(bad,common);
}
