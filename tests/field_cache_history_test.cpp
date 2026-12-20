#include "lagi/field_cache_history.h"
#include <cassert>
#include <iostream>
using namespace lagi;
static FieldCacheVariant v(unsigned id,unsigned offset=0x100) {
    FieldCacheVariant a;a.placement={-1,2,id};a.offset=offset;a.model=offset;a.generation=1;a.polygons=12;a.hasMatrix=true;return a;
}
int main() {
    FieldCacheHistory h;
    h.begin();h.add(v(1));h.add(v(2));h.add(v(3));auto d=h.finish();
    assert(h.initialized()&&!d.added&&!d.lod);
    h.begin();h.add(v(1));h.add(v(2,0x104));h.add(v(3));d=h.finish();
    assert(d.lod==1&&!d.added&&!d.removed&&!d.resource&&!d.reordered);
    h.begin();h.add(v(3));h.add(v(4));h.add(v(2,0x104));d=h.finish();
    assert(d.added==1&&d.removed==1&&d.reordered&&!d.lod);
    auto changed=v(2,0x104);changed.generation++;changed.matrix[3]=123;
    h.begin();h.add(v(3));h.add(v(4));h.add(changed);d=h.finish();
    assert(d.resource==1&&d.transform==1&&!d.lod&&!d.reordered);
    h.begin();h.add(v(3));h.add(v(3));d=h.finish();assert(d.ambiguous);
    h.begin();h.add(v(3));d=h.finish();assert(d.ambiguous);
    h.reset();assert(!h.initialized());
    h.begin();h.add(v(1));h.finish();
    h.begin();h.add(v(4));h.add(v(1));d=h.finish();assert(d.added==1&&!d.reordered);
    h.begin();h.add(v(1));d=h.finish();assert(d.removed==1&&!d.reordered);
    h.reset();
    auto a=v(1),b=v(2),c=v(3);
    b.sourceFirst=12;c.sourceFirst=24;
    h.begin();h.add(a);h.add(b);h.add(c);h.finish();
    b.offset+=4;b.polygons=8;c.sourceFirst=20;
    h.begin();h.add(a);h.add(b);h.add(c);d=h.finish();
    assert(d.lod==1 && d.samePolys==12 && d.shiftedPolys==12 && !d.reordered);
    c.sourceFirst=12;
    h.begin();h.add(a);h.add(c);d=h.finish();
    assert(d.removed==1 && d.samePolys==12 && d.shiftedPolys==12 && !d.reordered);
    c.sourceFirst=0;a.sourceFirst=12;
    h.begin();h.add(c);h.add(a);d=h.finish();
    assert(d.reordered && d.shiftedPolys==24 && !d.samePolys);
    c.matrix[0]++;a.generation=0;
    h.begin();h.add(c);h.add(a);d=h.finish();
    assert(d.transform==1 && d.resource==1 && !d.shiftedPolys && !d.samePolys);
    h.begin();h.add(c);h.add(a);d=h.finish();
    assert(d.samePolys==12 && !d.shiftedPolys);
    h.begin();h.add(c);h.add(c);d=h.finish();
    assert(d.ambiguous && !d.samePolys && !d.shiftedPolys);
    std::cout<<"PASS field placement delta classification\n";
}
