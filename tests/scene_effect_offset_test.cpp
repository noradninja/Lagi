#include "lagi/scene_effect_offset.h"
using lagi::separateEffectOffset;
static_assert(separateEffectOffset(0x7f,0x4a,0,0,0));
static_assert(!separateEffectOffset(0x7f,0,0,0,0));
static_assert(!separateEffectOffset(0x7f,8,0,0,0));
static_assert(!separateEffectOffset(0x7f,0x5a,0,0,0));
static_assert(!separateEffectOffset(0x3f,0x4a,0,0,0));
static_assert(!separateEffectOffset(0x7f,0x4a,0,-1,0));
int main(){}
