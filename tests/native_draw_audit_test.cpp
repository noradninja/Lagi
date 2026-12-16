#include "lagi/native_draw_audit.h"
#include <cassert>
#include <cstdio>
int main() {
    using namespace lagi;
    float wvp[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    const float a[4][3]={{-.5f,-.5f,.3f},{.5f,-.5f,.4f},{.5f,.5f,.5f},{-.5f,.5f,.6f}};
    auto x=nativeAuditProject(a,wvp,960,544);
    assert(x.valid&&x.left==240&&x.right==720&&x.top==136&&x.bottom==408);
    assert(x.minDepth==.3f&&x.maxDepth==.6f&&x.minY==-.5f&&x.maxY==.5f);
    const float b[4][3]={{0,0,0},{2,0,0},{2,2,0},{0,2,0}};
    auto y=nativeAuditProject(b,wvp,960,544);
    assert(y.valid&&y.right==960&&y.top==0);
    auto q=nativeAuditOverlap(x,y);
    assert(q.valid&&q.left==480&&q.right==720&&q.top==136&&q.bottom==272);
    assert(!nativeAuditOverlap(x,{}).valid);
    wvp[15]=-1;assert(!nativeAuditProject(a,wvp,960,544).valid);
    puts("PASS native draw projection, clipping and overlap bounds");
}
