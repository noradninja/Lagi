#include <arm_neon.h>
#include <stdint.h>

namespace lagi {
bool g_nativePointNeonRotateReady=false;
bool g_nativeNeonShadeGridReady=false;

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
            uint32_t bits;
            __builtin_memcpy(&bits,&corner[i][c],sizeof(bits));
            const uint32_t magnitude=bits&0x7fffffffu;
            if(magnitude && (magnitude<0x37800000u ||
                magnitude>0x3f800000u))return false;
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

// Run once before enabling either hot path. Scalar reference uses
// volatile intermediates to prevent auto-vectorization/fused arithmetic
// from turning this into a comparison of two copies of the same SIMD code.
unsigned native_neon_candidate_probe() {
    g_nativePointNeonRotateReady=false;
    g_nativeNeonShadeGridReady=false;
    uint32_t seed=0x504f494eu;
    const auto next=[&]() {
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        return seed;
    };
    bool rotateOk=true,shadeOk=true;
    for(unsigned trial=0;trial<512;++trial) {
        int32_t rows[3][4]{};
        int16_t vector[3]{},out[3]{};
        for(unsigned row=0;row<3;++row) {
            vector[row]=static_cast<int16_t>(next());
            for(unsigned axis=0;axis<3;++axis)
                rows[row][axis]=static_cast<int32_t>(next());
        }
        if(trial==0) {
            for(unsigned row=0;row<3;++row) {
                vector[row]=static_cast<int16_t>(-32768);
                rows[row][0]=(-2147483647-1);
                rows[row][1]=2147483647;
                rows[row][2]=0;
            }
        }
        native_point_neon_rotate(rows,vector,out);
        for(unsigned axis=0;axis<3;++axis) {
            volatile int64_t sum=0;
            for(unsigned row=0;row<3;++row)
                sum=sum+int64_t(rows[row][axis])*vector[row];
            rotateOk&=out[axis]==static_cast<int16_t>(sum>>16);
        }
        float corner[4][3]{},r[9]{},g[9]{},b[9]{};
        for(unsigned i=0;i<4;++i)
            for(unsigned c=0;c<3;++c)
                corner[i][c]=(float(next()&31u)-16.f)/31.f;
        if(trial==0)corner[0][0]=-0.f;
        shadeOk&=native_neon_shade_grid(corner,r,g,b);
        const float* actual[3]={r,g,b};
        for(unsigned c=0;c<3;++c) {
            const auto mid=[](float x,float y) {
                volatile float sum=x+y;
                volatile float half=sum*0.5f;
                return float(half);
            };
            const float a=corner[0][c],bb=corner[1][c],
                cc=corner[2][c],d=corner[3][c];
            const float ab=mid(a,bb),dc=mid(d,cc);
            const float expected[9]={a,ab,bb,mid(a,d),
                mid(ab,dc),mid(bb,cc),d,dc,cc};
            shadeOk&=__builtin_memcmp(actual[c],expected,sizeof(expected))==0;
        }
    }
    float bad[4][3]{},r[9]{},g[9]{},b[9]{};
    const uint32_t tiny=1u;
    __builtin_memcpy(&bad[3][2],&tiny,sizeof(tiny));
    shadeOk&=!native_neon_shade_grid(bad,r,g,b);
    g_nativePointNeonRotateReady=rotateOk;
    g_nativeNeonShadeGridReady=shadeOk;
    return unsigned(rotateOk)|(unsigned(shadeOk)<<1);
}
}
