#include "lagi/native_shop_indicators.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace lagi::shop;
struct Command {
    std::uint16_t control,mode,color,source,size;
    std::int16_t x,y;
    bool operator==(const Command&)const=default;
};
int main(int argc,char** argv){
    assert(argc==2);
    std::ifstream f(argv[1],std::ios::binary);assert(f);
    std::vector<std::uint8_t> bytes{std::istreambuf_iterator<char>(f),{}};
    Indicators art{};
    OverlayView v{0x06054000,bytes.data(),bytes.size()};
    assert(read_indicators(v,0x06077c80,art));
    assert((art[0]==Indicator{0x20d0,0x108,0,0,-14}));
    assert((art[1]==Indicator{0x20d0,0x108,16,0,-14}));
    Navigation n;n.rows.resize(11);
    std::vector<Command> cmds;
    auto draw=[&](bool pal=false){cmds.clear();emit_indicators(art,n,0x3100,pal,
        [&](auto c,auto m,auto p,auto s,auto z,auto x,auto y){cmds.push_back({c,m,p,s,z,x,y});});};
    draw();assert(cmds.empty());
    n.stage=Stage::List;draw();assert(cmds.size()==3);
    assert((cmds[0]==Command{0x1010,0x80,0x4680,0x20d0,0x108,144,-46}));
    assert((cmds[1]==Command{0x1000,0x80,0x4660,0x31b0,0x510,-150,40}));
    n.page=1;draw();assert(cmds.size()==4);
    assert((cmds[0]==Command{0x1000,0x80,0x4680,0x20d0,0x108,-104,-46}));
    n.page=2;draw();assert(cmds.size()==3&&cmds[0].x==-104);
    n.stage=Stage::Direction;n.direction=Direction::Sell;draw(true);
    assert(cmds.size()==3&&cmds[0].color==0x4670&&cmds[1].color==0x4660);
    assert((cmds[2]==Command{0x1000,0x80,0x4640,0x3200,0xc16,-155,53}));
    auto saved=art;bytes[0x06076626-v.base]=0;
    assert(!read_indicators(v,0x06077c80,art)&&art==saved);
    puts("PASS native shop indicators: descriptor, flip, texture relocation, palette, positions and boundaries");
}
