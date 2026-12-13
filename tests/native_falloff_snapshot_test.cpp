#include "lagi/native_falloff_snapshot.h"
#include <cassert>
#include <cstdio>
int main() {
    lagi::NativeFalloffPublisher p;
    std::int16_t native[32][4]{},fallback[32][3]{};
    for(unsigned i=0;i<32;++i)for(unsigned c=0;c<3;++c) {
        native[i][c]=static_cast<std::int16_t>(-1000+int(i)*77+int(c));
        fallback[i][c]=static_cast<std::int16_t>(200+i+c);
    }
    assert(!p.current());
    assert(lagi::native_falloff_row(p.current(),fallback,31)==fallback[31]);
    p.publish(native);
    auto first=p.current();
    for(unsigned i=0;i<32;++i)for(unsigned c=0;c<3;++c)
        assert(lagi::native_falloff_row(first,fallback,i)[c]==native[i][c]);
    native[0][3]=123;
    p.publish(native);assert(p.current()==first);
    native[17][1]=-32768;
    p.publish(native);auto second=p.current();assert(second!=first);
    assert((*first)[17][1]!=(*second)[17][1]);
    assert(lagi::native_falloff_row(second,fallback,17)[1]==-32768);
    p.clear();assert(!p.current());
    assert(lagi::native_falloff_row(p.current(),fallback,17)[1]==218);
    assert(lagi::native_falloff_row(second,fallback,17)[1]==-32768);
    p.publish(native);assert(p.current()!=second && *p.current()==*second);
    puts("PASS signed native falloff rows, immutable snapshots, padding, reuse and static reset");
}
