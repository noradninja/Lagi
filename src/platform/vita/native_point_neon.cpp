#include <arm_neon.h>
#include <stdint.h>

namespace lagi {
// Columns are packed as three rows of four signed 32-bit words.
// The fourth axis is padding, never a lighting component. A 32x16-bit
// product and three-product sum fit in signed 64 bits without overflow.
void native_point_neon_rotate(const int32_t rows[3][4],
    const int16_t vector[3],int16_t out[3]) {
    const auto r0=vld1q_s32(rows[0]);
    const auto r1=vld1q_s32(rows[1]);
    const auto r2=vld1q_s32(rows[2]);
    auto lo=vmull_n_s32(vget_low_s32(r0),vector[0]);
    auto hi=vmull_n_s32(vget_high_s32(r0),vector[0]);
    lo=vmlal_n_s32(lo,vget_low_s32(r1),vector[1]);
    hi=vmlal_n_s32(hi,vget_high_s32(r1),vector[1]);
    lo=vmlal_n_s32(lo,vget_low_s32(r2),vector[2]);
    hi=vmlal_n_s32(hi,vget_high_s32(r2),vector[2]);
    const auto words=vmovn_s32(vcombine_s32(vshrn_n_s64(lo,16),
        vshrn_n_s64(hi,16)));
    vst1_lane_s16(out,words,0);
    vst1_lane_s16(out+1,words,1);
    vst1_lane_s16(out+2,words,2);
}
}
