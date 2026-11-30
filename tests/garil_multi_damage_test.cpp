#include "lagi/garil_multi_damage.h"
#include <array>
#include <cassert>
#include <vector>
using namespace lagi;
struct Target{std::uint32_t m50_flags;std::int16_t m58;std::int8_t m5E_impactForce;};
struct Model{unsigned m52_targetableCount;Target* m54_targetables;};
struct Hooks{
    bool window{};unsigned polls{},numbers{},effects{},records{};std::vector<int> totals;
    std::vector<unsigned> order;
    void hitNumber(Target& t){assert(t.m50_flags&0x80000);++numbers;order.push_back(1);}
    void hitEffect(Target& t){assert(!(t.m50_flags&0xA0000));++effects;order.push_back(2);}
    void recordImpact(std::size_t m,unsigned i){assert((m==0&&i==0)||(m==1&&i==0));++records;order.push_back(3);}
    bool displayWindow(){++polls;return window;}
    void damageNumber(int n){totals.push_back(n);order.push_back(4);}
};
int main(){
    for(int hp:{100,60,59}){
        Target a[]{ {0xA0001,20,1},{0x80000,10,3},{0,999,2} };Target b[]{{0x80000,30,2}};
        std::array<Model,2> models{{{3,a},{1,b}}};GarilMultiDamageState s{std::int16_t(hp),0,false};
        std::uint32_t flags=0x40;std::uint8_t meter=1;Hooks h;
        assert(garilMultiUpdateDamage(models,s,flags,meter,h));
        assert(s.health==hp-60&&meter==3&&h.effects==3&&h.records==2&&h.numbers==(hp>60?3u:0u));
        assert(a[0].m50_flags==1&&a[1].m50_flags==0&&b[0].m50_flags==0);
        if(hp>60){assert(s.pending==60&&s.pendingDisplay&&h.totals.empty()&&flags==0x40);h.window=true;
            assert(!garilMultiUpdateDamage(models,s,flags,meter,h));assert(h.totals==std::vector<int>{60});}
        else{assert(flags==0x42&&h.totals==std::vector<int>{60});a[0].m50_flags=0x80000;
            assert(!garilMultiUpdateDamage(models,s,flags,meter,h));assert(a[0].m50_flags==0x80000);}
        assert(!s.pendingDisplay&&s.pending==0);
    }
    Target a[]{ {0x80000,0,0} };std::array<Model,1> models{{{1,a}}};GarilMultiDamageState s{1,0,false};
    std::uint32_t flags=0;std::uint8_t meter=0;Hooks h;h.window=true;
    assert(garilMultiUpdateDamage(models,s,flags,meter,h));assert(s.health==1&&h.totals==std::vector<int>{0});
    static_assert(garilMultiDamageWord(0xffff)==-1);static_assert(garilMultiDamageWord(0x8000)==-32768);
}
