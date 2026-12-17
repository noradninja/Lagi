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

// Same midpoint operation order as the scalar grid. Restrict inputs to
// bounded normal floats (or signed zero), so NEON flush-to-zero cannot
// affect any intermediate. Arbitrary diagnostic/nonfinite values fall back.
bool native_neon_shade_grid(const float corner[4][3],
    float r[9],float g[9],float b[9]) {
    for(unsigned i=0;i<4;++i)
        for(unsigned c=0;c<3;++c) {
            const float x=corner[i][c];
            if(x!=0.f && !(x>=0x1p-16f && x<=1.f) &&
                !(x<=-0x1p-16f && x>=-1.f))return false;
        }
    const auto load=[](const float* p) {
        return vcombine_f32(vld1_f32(p),vset_lane_f32(p[2],vdup_n_f32(0.f),0));
    };
    const auto midpoint=[](float32x4_t x,float32x4_t y) {
        return vmulq_n_f32(vaddq_f32(x,y),0.5f);
    };
    const auto a=load(corner[0]),bb=load(corner[1]);
    const auto c=load(corner[2]),d=load(corner[3]);
    const auto ab=midpoint(a,bb),dc=midpoint(d,c);
    const float32x4_t grid[9]={a,ab,bb,midpoint(a,d),
        midpoint(ab,dc),midpoint(bb,c),d,dc,c};
    for(unsigned i=0;i<9;++i) {
        r[i]=vgetq_lane_f32(grid[i],0);
        g[i]=vgetq_lane_f32(grid[i],1);
        b[i]=vgetq_lane_f32(grid[i],2);
    }
    return true;
}
}
