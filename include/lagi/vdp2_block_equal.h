#pragma once
#include <stddef.h>
namespace lagi {
// Exact byte equality; supports arbitrary alignment/length, no overreads.
// The Vita candidate is isolated in its own translation unit.
bool vdp2BlockEqual(const unsigned char* a,const unsigned char* b,size_t size);
const char* vdp2BlockCompareBackend();
}
