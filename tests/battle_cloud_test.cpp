#include "lagi/native_line_table.h"
#include "scalar.inc"
#include <fstream>

using s64 = std::int64_t;
using s32 = std::int32_t;
using u32 = std::uint32_t;
struct fixedPoint {
    s32 value;
    fixedPoint(s32 n):value(n){}
    s32 asS32() const { return value; }
};
static s32 sine[4096];
static fixedPoint getSin(unsigned i) { return sine[i]; }
static fixedPoint MTH_Mul(fixedPoint a, fixedPoint b) {
    return s32((std::int64_t(a.value)*b.value)>>16);
}
struct sVdp2PlaneTask {
    struct sLineScrollParams {
        void* m0_buffer;
        s32 m4_phaseSpeed=0x1e572, m8_freqPerLine=0xda764, mC_zoomAmplitude=0x4a31;
        s32 m10_scrollBaseSpeed=-0x60000, m14_scrollIncPerLine=0x6c1cc;
        s32 m18_phaseAccum=0, m1C_scrollBaseAccum=0;
    };
};
#include "wave.inc"

static void readFile(const char* name, void* data, size_t bytes) {
    std::ifstream f(name,std::ios::binary);
    assert(f.read(static_cast<char*>(data),bytes));
}
static void check(const char* name, float base) {
    readFile(name,memory.data(),memory.size());
    float4 s[8]{};
    s[0]={160,0,1,0}; s[1]={base,base,base,base}; s[2]={0,0,1,1};
    s[3]={0x24000,14,1,0}; s[7]={512,512,4,0};
    float state[8][4]{};
    state[3][0]=0x24000; state[3][1]=14; state[3][2]=1;
    std::array<s32,0xc00/4> live{};
    auto* dest=memory.data()+0x24000;
    for(int y=0;y<224;y++) live[3*y+1]=y<<16;
    sVdp2PlaneTask::sLineScrollParams params{live.data()};
    unsigned badBefore=0, changed=0, samples=0;
    for(int frame=0;frame<120;frame++) {
        updateWaveDistortionParams(&params);
        const auto original=live;
        std::memcpy(dest,live.data(),0xc00);
        auto before=lagi::buildNbg0LineRows(memory.data(),state);
        lagi::serializeNativeLineTable(live.data(),dest,224*3);
        assert(live==original);
        auto after=lagi::buildNbg0LineRows(memory.data(),state);
        for(int y=0;y<224;y++) {
            const float z=after[256+y][0];
            if(before[256+y][0]<0.63f || before[256+y][0]>1) ++badBefore;
            assert(z>=0.63f && z<=1 && z==live[3*y+2]/65536.f);
            assert(after[y][0]==live[3*y]/65536.f);
            assert(after[y][1]==live[3*y+1]/65536.f);
            if(frame%30) continue;
            for(int x=0;x<352;x++) {
                const float2 uv((x+.5f)/352,(y+.5f)/224);
                auto sample=[&](const lagi::Nbg0LineRows& rows){
                    return row_shader::sampleSceneNbg0(memory.data(),uv,s,reinterpret_cast<const unsigned char*>(rows.data()));
                };
                auto a=sample(after), b=sample(before), ref=sampleSceneNbg0(memory.data(),uv,s);
                assert(a.x==ref.x && a.y==ref.y && a.z==ref.z);
                changed+=(a.x!=b.x || a.y!=b.y || a.z!=b.z);
                ++samples;
            }
        }
    }
    assert(badBefore>0 && changed>0);
    std::printf("%s: out-of-range zoom %u/26880 before, 0 after. Changed %u/%u scalar samples.\n",name,badBefore,changed,samples);
}
int main(){
    readFile("sine.bin",sine,sizeof(sine));
    check("BTL_A7_2.bin",0x1f000);
    check("BTL_X0.bin",0x1e000);
}
