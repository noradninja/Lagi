#pragma once
#include "lagi/garil_boss_growth_camera.h"
#include <utility>
#include <vector>

namespace lagi {
// SH2 ADD/SUB operate modulo 2^32. Keep signed overflow out of host C++.
constexpr std::int32_t bossGrowthCameraSigned(std::uint32_t bits) {
    return bits<=0x7fffffffu?static_cast<std::int32_t>(bits):
        static_cast<std::int32_t>(std::int64_t(bits)-0x100000000ll);
}
struct BossGrowthCameraFrame {
    BossGrowthCameraVec eye{},target{};
    std::int32_t roll{};
};
// 0605F046: both live anchors are engine+104 for MDLCHG (factory flags1).
// Subtract grid+1C and +28 from the eye only, then add engine+1A0
// to both vectors. These are engine+3E8 (eye) and +3F4 (target).
inline BossGrowthCameraFrame composeBossGrowthCamera(const BossGrowthCameraSample& sample,
    const BossGrowthCameraVec& anchor,const BossGrowthCameraVec& gridOffset,
    const BossGrowthCameraVec& gridMotion,const BossGrowthCameraVec& scroll) {
    BossGrowthCameraFrame out;
    for(unsigned i=0;i<3;++i) {
        out.eye[i]=bossGrowthCameraSigned(std::uint32_t(anchor[i])+std::uint32_t(sample.eyeOffset[i])-
            std::uint32_t(gridOffset[i])-std::uint32_t(gridMotion[i])+std::uint32_t(scroll[i]));
        out.target[i]=bossGrowthCameraSigned(std::uint32_t(anchor[i])+std::uint32_t(sample.targetOffset[i])+std::uint32_t(scroll[i]));
    }
    out.roll=sample.roll;return out;
}
// Private resource copy; frame starts at zero and advances once AFTER
// publication, independent of the parent growth timeline's counter.
class BossGrowthCameraPlayback {
public:
    bool prepare(std::vector<std::uint8_t> bytes) {
        if(!bytes_.empty() || bytes.size()>0x1400)return false;
        BossGrowthCameraTrack track;
        if(!readBossGrowthCamera(bytes.data(),bytes.size(),4,track) || track.frames!=349)return false;
        bytes_=std::move(bytes);track_=track;return true;
    }
    bool finished() const {return !bytes_.empty() && frame_>=track_.frames;}
    unsigned frame() const {return frame_;}
    template<class Publish> bool step(const BossGrowthCameraVec& anchor,const BossGrowthCameraVec& gridOffset,
        const BossGrowthCameraVec& gridMotion,const BossGrowthCameraVec& scroll,Publish publish) {
        if(bytes_.empty() || finished())return false;
        BossGrowthCameraSample sample;
        if(!sampleBossGrowthCamera(bytes_.data(),bytes_.size(),track_,frame_,sample))return false;
        if(!publish(composeBossGrowthCamera(sample,anchor,gridOffset,gridMotion,scroll)))return false;
        ++frame_;return true;
    }
private:
    std::vector<std::uint8_t> bytes_;
    BossGrowthCameraTrack track_{};
    unsigned frame_{};
};
}
