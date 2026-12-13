#include "lagi/navigator_overlay_view.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
#include <cstdio>
int main(int argc,char** argv){
    if(argc!=3)return 2;
    const auto read=[](const char* name){
        std::ifstream f(name,std::ios::binary);
        return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(f)),{});
    };
    const auto a=read(argv[1]),b=read(argv[2]);
    const lagi::NavigatorOverlayView valley{a.data(),a.size(),0x06054000},garil{b.data(),b.size(),0x06054000};
    assert(valley.defaultText(lagi::navigatorDefaultTable("FLD_A3.PRG"))==0x0608122B);
    assert(garil.defaultText(lagi::navigatorDefaultTable("FLD_A5.PRG"))==0x06088E1F);
    assert(std::strcmp(valley.text(0x0608122B),"Deactivate Navigator")==0);
    assert(std::strcmp(garil.text(0x06088E1F),"Deactivate Navigator")==0);
    assert(std::strcmp(valley.text(0x0605DCE4),"Wind Net Control Panel")==0);
    assert(!garil.text(0) && !garil.text(0x06053FFF) && !garil.text(0xffffffffu));
    assert(!garil.defaultText(0) && !garil.defaultText(0xffffffffu));
    const std::uint8_t nonterminated[]={65,66};
    assert(!(lagi::NavigatorOverlayView{nonterminated,2,1}.text(1)));
    std::puts("PASS shared overlay-owned navigator strings and both native default tables");
}
