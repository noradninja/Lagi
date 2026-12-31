#include "lagi/native_line_color.h"
using lagi::nativeLineColor;
static_assert(nativeLineColor(0xad42, 0x4210) == 0xad42);
static_assert(nativeLineColor(0xad42, 0xffff) == 0xeb31);
static_assert(nativeLineColor(0xad42, 0x9060) == 0x8000);
static_assert(nativeLineColor(0xffff, 0xffff) == 0xffff);
static_assert(nativeLineColor(0x0000, 0x001f) == 0x000f);
int main() {}
