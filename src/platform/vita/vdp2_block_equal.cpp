#include "lagi/vdp2_block_equal.h"
#include <stdint.h>
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
#include <arm_neon.h>
#define LAGI_VDP2_COMPARE_HAS_NEON 1
#else
#define LAGI_VDP2_COMPARE_HAS_NEON 0
#endif
#if defined(LAGI_PLATFORM_VITA) && LAGI_PLATFORM_VITA && !LAGI_VDP2_COMPARE_HAS_NEON
#error "LAGI_VDP2_NEON_BLOCK_COMPARE requires ARM NEON"
#endif

namespace lagi {
const char* vdp2BlockCompareBackend() {
#if LAGI_VDP2_COMPARE_HAS_NEON
    return "arm-neon";
#else
    return "portable-xor";
#endif
}
bool vdp2BlockEqual(const unsigned char* a,const unsigned char* b,size_t size) {
    // Reduce XOR differences with OR; no hash collision or lossy sampling.
    // Check in bounded groups so changed blocks can exit early.
#if LAGI_VDP2_COMPARE_HAS_NEON
    while(size>=256) {
        uint8x16_t d0=vdupq_n_u8(0),d1=d0,d2=d0,d3=d0;
        for(unsigned j=0;j<256;j+=64) {
            d0=vorrq_u8(d0,veorq_u8(vld1q_u8(a+j),vld1q_u8(b+j)));
            d1=vorrq_u8(d1,veorq_u8(vld1q_u8(a+j+16),vld1q_u8(b+j+16)));
            d2=vorrq_u8(d2,veorq_u8(vld1q_u8(a+j+32),vld1q_u8(b+j+32)));
            d3=vorrq_u8(d3,veorq_u8(vld1q_u8(a+j+48),vld1q_u8(b+j+48)));
        }
        const auto d=vorrq_u8(vorrq_u8(d0,d1),vorrq_u8(d2,d3));
        const auto folded=vorr_u8(vget_low_u8(d),vget_high_u8(d));
        if(vget_lane_u64(vreinterpret_u64_u8(folded),0)!=0)return false;
        a+=256;b+=256;size-=256;
    }
    while(size>=16) {
        const auto d=veorq_u8(vld1q_u8(a),vld1q_u8(b));
        const auto folded=vorr_u8(vget_low_u8(d),vget_high_u8(d));
        if(vget_lane_u64(vreinterpret_u64_u8(folded),0)!=0)return false;
        a+=16;b+=16;size-=16;
    }
#else
    // Host fixture exercises the same exact XOR/OR equality semantics.
    while(size>=8) {
        uint64_t x,y;
        __builtin_memcpy(&x,a,8);__builtin_memcpy(&y,b,8);
        if((x^y)!=0)return false;
        a+=8;b+=8;size-=8;
    }
#endif
    while(size){if(*a++!=*b++)return false;--size;}
    return true;
}
}
