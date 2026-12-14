#include "lagi/ground_projection_audit.h"
#include <cassert>
#include <cmath>
#include <cstdio>
int main() {
    const float view[12]={1,0,0,0,0,1,0,0,0,0,1,0};
    auto p=lagi::projectGroundReference(view,0,0,1,1,1);
    assert(p.visible&&p.x==176&&p.y==112&&p.viewZ==1);
    p=lagi::projectGroundReference(view,0.5f,0.25f,2,1,1);
    assert(p.visible&&p.x==220&&p.y==98);
    const auto wide=lagi::projectGroundReference(view,0.5f,0.25f,2,0.75f,1);
    assert(wide.visible&&wide.x==209&&wide.y==98);
    auto dot=lagi::groundReferenceDot(wide,1.f/0.75f);
    assert(dot.valid&&dot.x==220&&dot.y==98);
    const float transform[8]={2,3,1,0,0,1,100,200};
    auto map=lagi::groundReferenceMap(transform,dot,2);
    assert(map.x==544&&map.y==402);
    assert(!lagi::projectGroundReference(view,0,0,-1,1,1).visible);
    assert(!lagi::projectGroundReference(view,2,0,1,1,1).visible);
    assert(!lagi::groundReferenceDot(wide,0).valid);
    const auto lowered=lagi::projectGroundReference(view,0.5f,0.22f,2,1,1);
    assert(lowered.visible&&lowered.y>p.y);
    const float movedView[12]={1,0,0,-1,0,1,0,-2,0,0,1,3};
    p=lagi::projectGroundReference(movedView,1,2,1,1,1);
    assert(p.visible&&p.x==176&&p.y==112&&p.viewZ==4);
    puts("PASS ground reference projection, inverse-wide native dot, map transform and invalid inputs");
}
