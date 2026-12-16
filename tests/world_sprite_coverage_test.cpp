#include "lagi/world_sprite_coverage.h"
#include <cassert>
#include <cstdio>
int main(){
    using lagi::worldSpriteCoveragePixels;
    const float full[4][2]={{-1,1},{1,1},{1,-1},{-1,-1}};
    const float big[4][2]={{-2,2},{2,2},{2,-2},{-2,-2}};
    const float half[4][2]={{0,1},{2,1},{2,-1},{0,-1}};
    const float outside[4][2]={{2,1},{3,1},{3,-1},{2,-1}};
    const float degenerate[4][2]={{0,0},{0,0},{1,1},{1,1}};
    const float diamond[4][2]={{0,1},{1,0},{0,-1},{-1,0}};
    assert(worldSpriteCoveragePixels(full,960,544)==522240);
    assert(worldSpriteCoveragePixels(big,960,544)==522240);
    assert(worldSpriteCoveragePixels(half,960,544)==261120);
    assert(worldSpriteCoveragePixels(outside,960,544)==0);
    assert(worldSpriteCoveragePixels(degenerate,960,544)==0);
    assert(worldSpriteCoveragePixels(diamond,960,544)==261120);
    puts("PASS clipped sprite triangle coverage");
}
