#include "lagi/field_subdivision_slots.h"
#include "lagi/field_subdivision_cache.h"
#include "neptune/subdivision_topology.h"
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
    // The new leading polygon must address the new topology suffix.
    // Geometry at surviving addresses is unchanged, shading can animate.
    std::uint16_t indices[10*24];
    assert(neptune::writeSubdivisionTopology(indices,240,10));
    lagi::FieldSubdivPositionSlot tags[10]{};
    for(unsigned i=0;i<7;++i) tags[i].remember({float(i+1)});
    unsigned hits=0, xyz[90]{}, shade[90]{};
    for (unsigned p=0;p<10;++p) {
        unsigned slot=m.physical(p);
        if (p<8 && tags[slot].matches({float(p)})) ++hits;
        if (p>=8) assert(p==slot);
        for(unsigned j=0;j<9;++j) {
            xyz[9*slot+j]=p*9+j;
            shade[9*slot+j]=100+p;
        }
    }
    assert(hits==7);
    for(unsigned p:{0u,3u,1u,5u,9u,8u}) {
        for(unsigned k=0;k<24;++k) {
            unsigned v=indices[24*m.physical(p)+k];
            assert(xyz[v]==p*9+neptune::kSubdivisionGridTriangles[k]);
            assert(shade[v]==100+p);
        }
    }
    tags[m.physical(1)].invalidate();
    assert(!tags[m.physical(1)].matches({1.f}));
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
    // Returning from an incompatible route starts at identity.
    m.clear();
    assert(m.plan(b,8) && !m.common && !m.kept);
    for(unsigned p=0;p<8;++p) assert(m.physical(p)==p);
    m.clear();
    assert(!m.size() && m.physical(1)==1);
}
