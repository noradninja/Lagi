#include "lagi/garil_boss_growth_stats.h"
#include <array>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <vector>
struct Original {
    std::vector<unsigned char> bytes;unsigned base;
    Original(const char* name,unsigned b):base(b){std::ifstream f(name,std::ios::binary);bytes.assign(std::istreambuf_iterator<char>(f),{});}
    unsigned word(unsigned a)const{const auto i=a-base;assert(i+1<bytes.size());return unsigned(bytes[i])*256+bytes[i+1];}
    unsigned longword(unsigned a)const{return (word(a)<<16)|word(a+2);}
};
enum class Level:unsigned char{};
struct Stats{
    Level m1_dragonLevel{};
    int m1A_dragonCursorX{1024},m1C_dragonCursorY{-1024},mB6_dragonArchetype{2};
    int m10_currentHP{12},m14_currentBP{3},mB8_maxHP{700},mBA_maxBP{140};
    unsigned xp{1234},dyne{5678};
};
struct Dragon{int mC_dragonType{},m10_cursorX{4},m12_cursorY{5},m1C_dragonArchetype{6};};
int main(int argc,char** argv){
    assert(argc==3);const Original main(argv[1],0x06006000),common(argv[2],0x00200000);
    assert(main.word(0x0600ba30)==0x50d4 && main.word(0x0600ba32)==0x80e1);
    assert(main.word(0x0600ba36)==0x81ed && main.word(0x0600ba38)==0x81ee);
    assert(main.word(0x0600ba3c)==0xba1e && main.longword(0x0600ba94)==0x0600f908);
    assert(main.word(0x0600ba4a)==0x85ed && main.word(0x0600ba4c)==0x8138);
    assert(main.word(0x0600ba4e)==0x85ee && main.word(0x0600ba50)==0x8139);
    assert(main.word(0x0600ba80)==0x00b6 && main.word(0x0600ba82)==0x00ba);
    assert(main.word(0x0600ba58)==0x1237 && main.word(0x0600ba5a)==0x7002);
    assert(main.word(0x0600ba5e)==0x81e8 && main.word(0x0600ba66)==0x81ea);
    assert(main.longword(0x0600f950)==0x002089fc);
    for(unsigned current=0;current<5;++current){
        for(unsigned next=0;next<9;++next){
            Stats s;s.m1_dragonLevel=static_cast<Level>(current);const auto before=s;
            Dragon d;d.mC_dragonType=int(next);
            unsigned recalcCalls=0;
            auto recalc=[&]{++recalcCalls;assert(unsigned(s.m1_dragonLevel)==next&&!s.m1A_dragonCursorX&&!s.m1C_dragonCursorY);s.mB6_dragonArchetype=0;s.mB8_maxHP=300+common.word(0x002089fc+4*next);s.mBA_maxBP=40+common.word(0x002089fe + 4*next);};
            {
                lagi::BossGrowthStatsTransaction<Stats> t(s);
                assert(t.stage(current,next)==(next==current+1));
                if(next==current+1){assert(!t.stage(current,next));assert(s.m10_currentHP==12 && s.m14_currentBP==3 && !recalcCalls);}
            }
            assert(s.m1_dragonLevel==before.m1_dragonLevel && s.m1A_dragonCursorX==before.m1A_dragonCursorX && s.m1C_dragonCursorY==before.m1C_dragonCursorY && !recalcCalls);
            if(next!=current+1)continue;
            {
                lagi::BossGrowthStatsTransaction<Stats> t(s);assert(t.stage(current,next));
                d.mC_dragonType=int(current);assert(!t.commit(d,recalc));assert(!recalcCalls);
                d.mC_dragonType=int(next);assert(t.commit(d,recalc));assert(recalcCalls==1);
                assert(!t.commit(d,recalc));assert(recalcCalls==1);
            }
            assert(unsigned(s.m1_dragonLevel)==next && s.m10_currentHP==s.mB8_maxHP && s.m14_currentBP==s.mBA_maxBP);
            assert(d.m10_cursorX==0 && d.m12_cursorY==0 && d.m1C_dragonArchetype==0);
            assert(s.xp==before.xp && s.dyne==before.dyne);
        }
    }
}
