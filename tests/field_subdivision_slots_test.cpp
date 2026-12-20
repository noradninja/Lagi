#include "lagi/field_subdivision_slots.h"
#include <cassert>
#include <random>
#include <vector>
struct Range { lagi::FieldPlacementKey key; unsigned polygonEnd; };
using List=std::vector<Range>;
static void add(List& l,unsigned id,unsigned n) {
    lagi::FieldPlacementKey k{};
    k.generation=id?1:0; k.object=id; k.polygons=n;
    l.push_back({k,(l.empty()?0:l.back().polygonEnd)+n});
}
int main() {
    static lagi::FieldSubdivisionSlots m;
    List a,b;
    add(a,1,3); add(a,2,4);
    add(b,3,1); add(b,1,3); add(b,2,4);
    assert(m.plan(a,7) && !m.kept);
    assert(m.plan(b,8) && m.shifted==7 && m.physical(0)==7 && !m.common);
    assert(m.plan(b,8) && m.common==8 && m.kept==8);
    assert(m.plan(a,7) && m.shifted==7 && m.physical(7)==7);
    a[0].key.matrix[3]++;
    a[1].key.generation++;
    assert(m.plan(a,7) && !m.kept);
    assert(!m.plan(a,6) && !m.size());
    List full; add(full,1,7281);
    assert(m.plan(full,7281) && m.physical(7280)*9+8<65536);
    assert(!m.plan(full,7282));
    assert(!m.plan(List(513),1));
    std::mt19937 gen(57);
    for(unsigned trial=0;trial<5000;++trial) {
        List l;
        for(unsigned j=1+gen()%60;j;--j) {
            unsigned id=gen()%30;
            add(l,id,id%7+1);
        }
        unsigned n=l.back().polygonEnd;
        assert(m.plan(l,n));
        std::vector<bool> seen(n);
        for (unsigned p=0;p<n;++p) {
            unsigned s=m.physical(p);
            assert(s<n && !seen[s]);
            seen[s]=true;
        }
        assert(m.physical(n)==n);
    }
    m.clear();
    assert(!m.size() && m.physical(1)==1);
}
