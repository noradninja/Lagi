#include "lagi/e022_dragon_cue.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>
int main(int argc,char** argv){
    assert(argc==2);
    std::ifstream in(argv[1],std::ios::binary);assert(in);
    std::vector<std::uint8_t> prg{std::istreambuf_iterator<char>(in),{}};
    lagi::E022DragonCue cue;
    assert(lagi::readE022DragonCue(prg.data(),prg.size(),1,cue));
    assert(cue.bone==8&&cue.minimum==0xaa24ae&&cue.maximum==0xee68f3&&cue.sound==11);
    for(unsigned i=0;i<9;++i){lagi::E022DragonCue c;assert(lagi::readE022DragonCue(prg.data(),prg.size(),i,c));}
    assert(!lagi::readE022DragonCue(prg.data(),prg.size(),9,cue));
    assert(!lagi::readE022DragonCue(prg.data(),prg.size()-1,1,cue));
    lagi::E022DragonCueState s;
    assert(s.update(cue,cue.maximum)==-1);
    assert(s.update(cue,cue.minimum)==11);
    assert(s.update(cue,cue.minimum)==-1);
    s.previous=std::uint32_t(cue.minimum)+0x222222;
    assert(s.update(cue,cue.minimum)==-1); // strict threshold
    s.previous=std::uint32_t(cue.minimum)+0x222223;
    assert(s.update(cue,cue.minimum)==11);
    s.previous=std::uint32_t(cue.maximum)+0x222223;
    assert(s.update(cue,cue.maximum)==11); // inclusive upper bound
    s.previous=std::uint32_t(cue.minimum)+0x400000;
    assert(s.update(cue,cue.minimum-1)==-1); // outside range
    cue.sound=-1;s.previous=std::uint32_t(cue.maximum)+0x400000;
    assert(s.update(cue,cue.maximum)==-1);
    assert(lagi::e022DragonAngleDelta(0x0fffffff,0)==-1);
    assert(lagi::e022DragonAngleDelta(0,0x0fffffff)==1);
    assert(lagi::e022DragonAngleDelta(0x08000000,0)==-0x08000000);
    assert(lagi::e022DragonAngleDelta(-2147483647,0x7fffffffu)==2);
    prg[0xa045]=1;assert(!lagi::readE022DragonCue(prg.data(),prg.size(),1,cue));
    std::cout<<"E022 original dragon cue and wrapped angle update: PASS\n";
}
