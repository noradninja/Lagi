#include "lagi/particle_extent.h"
static_assert(lagi::particleExtent(0, 1)==1);
static_assert(lagi::particleExtent(0,-1)==-1);
static_assert(lagi::particleExtent(0, 0)==0);
static_assert(lagi::particleExtent(1, 65536)==1);
static_assert(lagi::particleExtent(-7,-65536)==-7);
int main(){}
