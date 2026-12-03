// Generate growth_pulse_generated.inc by extracting the patched upstream
// s_battleDragon_UpdateAnimationState from battleDragon.cpp. This fixture
// exercises that function with controlled color and engine service doubles.
#include "lagi/garil_boss_growth_pulse.h"
#include <array>
#include <cassert>
#include <cstdint>
using u32=std::uint32_t;using s8=std::int8_t;using u8=std::uint8_t;
using s32=std::int32_t;using s64=std::int64_t;
struct fixedPoint {
    s32 v{};s32 asS32()const{return v;}
    static fixedPoint fromInteger(int x){return {x*65536};}
    static fixedPoint fromS32(s64 x){return {static_cast<s32>(x)};}
    explicit operator s32()const{return v;}
    fixedPoint& operator=(s32 x){v=x;return *this;}
    friend fixedPoint operator+(fixedPoint a,fixedPoint b){return {a.v+b.v};}
    friend fixedPoint operator-(fixedPoint a,fixedPoint b){return {a.v-b.v};}
};
using sVec3_FP=std::array<fixedPoint,3>;
struct s_battleDragon {u32 m1C0_statusModifiers{};std::array<s8,4> m244{},m248{};int m210{},m20C{};fixedPoint m208;};
struct s_battleGrid {sVec3_FP m1F0{{{4*65536},{8*65536},{12*65536}}};};
struct Overlay{s_battleDragon* m18_dragon{};s_battleGrid* m8_gridTask{};};
struct Manager{Overlay* m10_battleOverlay{};};static Manager* gBattleManager{};
struct Generic {unsigned getSaturnPtr(unsigned a){return a;}} generic;static auto* g_BTL_GenericData=&generic;
s32 readSaturnS32(unsigned a){const int table[]{5,10,27,24,24,5,24,5,5,0,31,16};assert(a>=0x060ae38c&&a<0x060ae3bc);return table[(a-0x060ae38c)/4];}
static sVec3_FP lastColor{};static unsigned publications{};
struct s_RGB8 {static s_RGB8 fromVector(const sVec3_FP& v){lastColor=v;return {};}u32 toU32()const{return 0;}};
void setupLightColor(u32){++publications;}
void playSystemSoundEffect(int){assert(false);}
#include "growth_pulse_generated.inc"
int main(){
    s_battleDragon d;s_battleGrid g;Overlay o{&d,&g};Manager m{&o};gBattleManager=&m;
    for(unsigned frame=1;frame<=236;++frame){
        if(frame==3||frame==46||frame==91||frame==136)d.m1C0_statusModifiers|=0x8000;
        const auto active=s_battleDragon_UpdateAnimationState(&d);
        assert(!(d.m1C0_statusModifiers&0x8000));
        assert(active==(frame>=3&&frame<=235));
        if(frame==3){assert(d.m244[3]==0x12&&d.m210==39&&d.m20C==0);assert(lastColor[0].v==4*65536/40);}
        if(frame==42||frame==85){assert(d.m210==10&&d.m20C==1&&lastColor[0].v==4*65536);}
        if(frame==46)assert(d.m244[3]==0x32&&d.m210==39&&d.m20C==0);
        if(frame==91)assert(d.m244[3]==0x72&&d.m210==79&&d.m20C==0);
        if(frame==136)assert(static_cast<u8>(d.m244[3])==0xf2&&d.m210==79&&d.m20C==0);
        if(frame==215)assert(d.m210==20&&d.m20C==1&&lastColor[0].v==4*65536);
        if(frame==235)assert(!d.m210&&!d.m244[3]&&!d.m248[3]&&lastColor[0].v==0);
    }
    assert(publications==233);
}
