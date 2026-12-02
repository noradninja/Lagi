#include "lagi/garil_boss_growth_camera.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
int main(int argc,char** argv) {
    assert(argc==3);
    auto load=[](const char* path){std::ifstream f(path,std::ios::binary);return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(f)),{});};
    const auto p=load(argv[1]),m=load(argv[2]);
    auto w=[&](unsigned a){return lagi::bossGrowthRead16(p.data()+a-0x06054000);};
    auto l=[&](unsigned a){return lagi::bossGrowthRead32(p.data()+a-0x06054000);};
    assert(l(0x060a96a8)==0x060a9708 && w(0x060a96ac)==4);
    assert(w(0x06060e3a)==0x1400 && m.size()==4924);
    assert(l(0x06060ef8)==0x0605f6ec && l(0x0605f7c8)==0x0605f046);
    assert(w(0x0605f720)==0x004c && w(0x0605f722)==0xc90f && w(0x0605f726)==0x8547);
    assert(w(0x0605f728)==0x600d && w(0x0605f72a)==0xc810 && w(0x0605f736)==0xc820 && w(0x0605f742)==0xc840);
    assert(w(0x0605f0e6)==0xc903 && w(0x0605f108)==0x025d && w(0x0605f10a)==0x4208 && w(0x0605f10e)==0x4208);
    assert(w(0x0605f5ec)==0x023d && w(0x0605f5f0)==0x4228 && w(0x0605f5f2)==0x0426);
    assert(w(0x0605f600)==0x85e4 && w(0x0605f602)==0x7001 && w(0x0605f60a)==0x3303);
    using namespace lagi;
    BossGrowthCameraTrack t;assert(readBossGrowthCamera(m.data(),m.size(),4,t));
    assert(t.frames==349 && t.flags==0x78 && t.eye==0x20 && t.target==0x850 && t.roll==0x1080);
    BossGrowthCameraSample s;
    for(unsigned f=0;f<t.frames;++f){
        assert(sampleBossGrowthCamera(m.data(),m.size(),t,f,s));
        for(unsigned a=0;a<3;++a){
            assert(s.eyeOffset[a]==bossGrowthSigned16(m.data()+0x20+6*f+2*a)*16);
            assert(s.targetOffset[a]==bossGrowthSigned16(m.data()+0x850+6*f+2*a)*16);
        }
        assert(s.roll==bossGrowthSigned16(m.data()+0x1080+2*f)*65536);
    }
    assert(sampleBossGrowthCamera(m.data(),m.size(),t,0,s));
    assert((s.eyeOffset==BossGrowthCameraVec{-1791*16,991*16,-1923*16}));
    assert((s.targetOffset==BossGrowthCameraVec{-4*16,38*16,-578*16} && s.roll==208*65536));
    assert(sampleBossGrowthCamera(m.data(),m.size(),t,179,s));
    assert((s.eyeOffset==BossGrowthCameraVec{1496*16,2644*16,-3086*16} && s.roll==-146*65536));
    assert(sampleBossGrowthCamera(m.data(),m.size(),t,348,s));
    assert((s.eyeOffset==BossGrowthCameraVec{16,0,3841*16} && s.targetOffset==BossGrowthCameraVec{} && s.roll==0));
    assert(!sampleBossGrowthCamera(m.data(),m.size(),t,349,s));
    assert(!sampleBossGrowthCamera(m.data(),t.roll+697,t,348,s));
    assert(!readBossGrowthCamera(m.data(),m.size(),0,t));
    assert(!readBossGrowthCamera(m.data(),0x1080+697,4,t));
    auto bad=m;bad[4]=0xff;assert(!readBossGrowthCamera(bad.data(),bad.size(),4,t));
    bad=m;bad[31]=0x79;assert(!readBossGrowthCamera(bad.data(),bad.size(),4,t));
    bad=m;bad[23]=0x20;bad[22]=0;assert(!readBossGrowthCamera(bad.data(),bad.size(),4,t));
    assert(!readBossGrowthCamera(nullptr,0,4,t));
}
