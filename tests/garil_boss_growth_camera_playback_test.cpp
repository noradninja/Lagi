#include "lagi/garil_boss_growth_camera_playback.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <limits>
using namespace lagi;
static std::vector<std::uint8_t> load(const char* path) {
    std::ifstream f(path,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};
}
int main(int argc,char** argv) {
    assert(argc==3);const auto p=load(argv[1]),bytes=load(argv[2]);
    auto w=[&](unsigned a){return bossGrowthRead16(p.data()+a-0x06054000);};
    auto l=[&](unsigned a){return bossGrowthRead32(p.data()+a-0x06054000);};
    assert(w(0x0605f228)==0x5027 && w(0x0605f234)==0x533a && w(0x0605f298)==0x3128);
    assert(w(0x0605f388)==0x3e8 && w(0x0605f38e)==0x3f4 && w(0x0605f394)==0x1a0);
    assert(w(0x0605f91e)==0x3f4 && w(0x0605f920)==0x3e8 && w(0x06060eec)==0x104);
    assert(l(0x0605f6d0)==0x0607aeb8 && l(0x0605f6d4)==0x0607abe8 && w(0x0607ac5a)==0xbc);
    BossGrowthCameraTrack track;assert(readBossGrowthCamera(bytes.data(),bytes.size(),4,track));
    BossGrowthCameraPlayback camera;
    const BossGrowthCameraVec zero{};
    assert(!camera.step(zero,zero,zero,zero,[](auto){return true;}));
    assert(!camera.prepare({1,2,3}));assert(camera.prepare(bytes));assert(!camera.prepare(bytes));
    assert(!camera.step(zero,zero,zero,zero,[](auto){return false;}));assert(camera.frame()==0);
    unsigned calls=0;
    for(unsigned i=0;i<349;++i) {
        BossGrowthCameraVec anchor{int(i)*5,100,-200},offset{100,200,300},motion{-10,20,-30},scroll{5,-8,19};
        BossGrowthCameraSample raw;assert(sampleBossGrowthCamera(bytes.data(),bytes.size(),track,i,raw));
        assert(camera.frame()==i && !camera.finished());
        assert(camera.step(anchor,offset,motion,scroll,[&](const BossGrowthCameraFrame& f){
            ++calls;for(unsigned j=0;j<3;++j) {
                assert(f.eye[j]==anchor[j]+raw.eyeOffset[j]-offset[j]-motion[j]+scroll[j]);
                assert(f.target[j]==anchor[j]+raw.targetOffset[j]+scroll[j]);
            }assert(f.roll==raw.roll);return true;
        }));
    }
    assert(camera.finished() && calls==349 && !camera.step(zero,zero,zero,zero,[](auto){return true;}));
    BossGrowthCameraSample s;s.eyeOffset[0]=1;
    BossGrowthCameraVec max{std::numeric_limits<std::int32_t>::max(),0,0};
    assert(composeBossGrowthCamera(s,max,zero,zero,zero).eye[0]==std::numeric_limits<std::int32_t>::min());
}
