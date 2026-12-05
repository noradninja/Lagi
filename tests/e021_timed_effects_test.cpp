#include "lagi/e021_timed_effects.h"
#include <cassert>
#include <fstream>
#include <iterator>
using namespace lagi;
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>(f),{});
    constexpr unsigned base=0x06054000;
    std::vector<E021TimedEffect> rows;
    auto decode=[&]{return decodeE021TimedEffects({bytes.data(),bytes.size(),base},0x06060d3c,rows);};assert(decode());
    assert(rows.size()==208&&rows.front().remainingHalf==3110&&rows.back().remainingHalf==863);
    unsigned a=0,b=0;
    for(unsigned i=0;i<rows.size();++i){const auto& r=rows[i];if(r.factory==0x060582b2)++a;else{assert(r.factory==0x060583fa&&i>=93&&i<=99);++b;}}
    assert(a==201&&b==7);
    for(int stride=1;stride<=32;++stride){
        E021TimedEffectCursor s;unsigned dispatched=0;
        auto call=[&](const E021TimedEffect& r){assert(r.descriptor==rows.at(dispatched).descriptor);++dispatched;return true;};
        for(int half=3450;half>=0;half-=stride){assert(s.update(rows,false,half,call));assert(dispatched==unsigned(std::count_if(rows.begin(),rows.end(),[&](auto& r){return r.remainingHalf>=unsigned(half);})));assert(s.index==dispatched);}
        assert(s.update(rows,false,0,call)&&s.finished&&dispatched==208);
    }
    E021TimedEffectCursor s;unsigned calls=0;
    assert(!s.update(rows,false,0,[&](auto&){return calls++!=12;})&&s.index==12&&!s.finished);
    assert(s.update(rows,false,0,[&](auto& r){assert(r.descriptor==rows[s.index].descriptor);return true;})&&s.index==208&&!s.finished);
    assert(s.update(rows,false,0,[](auto&){assert(false);return true;})&&s.finished);
    for(unsigned i=0;i<=208;++i){E021TimedEffectCursor cancelled;cancelled.index=i;assert(cancelled.update(rows,true,0,[](auto&){assert(false);return true;})&&cancelled.finished);}
    auto invalid=[&](unsigned address,std::uint8_t value){auto& q=bytes.at(address-base);auto old=q;q=value;assert(!decode());assert(rows.size()==208);q=old;};
    invalid(0x06060d3c,0xff);invalid(0x06060370,0xff);invalid(0x0606037c,0x7f);invalid(0x06060374,0xff);invalid(0x06060378,0xff);invalid(0x0605efb4,0xff);invalid(0x06060d30,1);invalid(0x06060d34,1);invalid(0x06060d38,1);
}
