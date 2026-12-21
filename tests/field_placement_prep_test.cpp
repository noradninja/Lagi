#include "lagi/field_placement_prep.h"
#include <cassert>
#include <cstdio>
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
    static lagi::FieldSubdivisionSlots slots;
    static lagi::FieldPlacementPrep proof;
    auto& c=proof.continuity;
    List a,b;
    add(a,1,3); add(a,2,2);
    add(b,3,2); add(b,1,3); add(b,2,2);
    std::uint16_t mat[]={2,3,4,7,8};
    std::uint8_t bits[]={1,0,1,0,0}, out[7]{};
    assert(slots.plan(a,5,&c) && !proof.matches(0,mat,3));
    proof.capture(5,mat,bits);
    assert(slots.plan(b,7,&c) && !proof.matches(0,mat,2));
    assert(proof.matches(1,mat,3) && proof.matches(2,mat+3,2));
    proof.transfer(1,out+2,3);
    assert(out[2] && !out[3] && out[4]);
    mat[1]=9;
    assert(!proof.matches(1,mat,3));
    mat[1]=3;
    assert(!proof.matches(2,mat+3,3));
    // The new leading range occupies slots 5,6. Shrinking to six
    // loses its second address and must reject the whole range.
    List shrink; add(shrink,3,2);add(shrink,1,3);add(shrink,4,1);
    assert(slots.plan(shrink,6,&c) && c.source(0)>=7 && c.source(1)==2);
    shrink[1].key.generation++;
    assert(slots.plan(shrink,6,&c) && c.source(1)>=6);
    shrink[0].key.matrix[0]++;
    assert(slots.plan(shrink,6,&c) && c.source(0)>=6);
    assert(!slots.plan(shrink,4,&c) && !c.size);
    proof.reset();
    assert(!proof.matches(1,mat,3));
    std::mt19937 gen(104);
    List old;
    std::vector<unsigned> previous;
    unsigned certified=0;
    for(unsigned frame=0;frame<5000;++frame) {
        List cur;
        for(unsigned n=1+gen()%35;n;--n) {
            unsigned id=gen()%24;
            add(cur,id,1+id%6);
        }
        unsigned count=cur.back().polygonEnd;
        assert(slots.plan(cur,count,&c));
        unsigned start=0;
        for(unsigned j=0;j<cur.size();++j) {
            unsigned from=c.source(j);
            if (from<previous.size()) {
                ++certified;
                unsigned i=0;
                while(old[i].polygonEnd<=from) ++i;
                assert(cur[j].key.generation && cur[j].key==old[i].key);
                assert(from==(i?old[i-1].polygonEnd:0));
                for(unsigned p=start;p<cur[j].polygonEnd;++p)
                    assert(slots.physical(p)==previous.at(from+p-start));
            }
            start=cur[j].polygonEnd;
        }
        old=cur;
        previous.resize(count);
        for(unsigned p=0;p<count;++p)previous[p]=slots.physical(p);
    }
    assert(certified>1000);
    std::printf("PASS %u complete placement proofs over 5000 transitions\n",certified);
}
