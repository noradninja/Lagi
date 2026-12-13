#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
using s16 = std::int16_t;
using u16 = std::uint16_t;
using s32 = std::int32_t;
struct sAnimTrackStatus { unsigned currentStep=0; int delay=0; s32 value=0; };
struct Pose {
    std::array<s32,3> m18_scale{65536,65536,65536}, m3C_halfScale{};
    std::array<sAnimTrackStatus,9> m48{};
};
struct Animation {
    struct Track { std::array<u16,9> m0_tracksLength{}; std::array<std::vector<s16>,9> m14_trackData; };
    unsigned m4_numFrames=0;
    std::vector<Track> m8_trackHeader;
};
struct s_3dModel {
    unsigned m10_currentAnimationFrame=0, m12_numBones=0;
    Animation* m30_pCurrentAnimation=nullptr;
    std::vector<Pose> m2C_poseData;
};
#include "production.inc"

// Independent track decoder: the native 06022D44 routine reads a signed
// initial sample times 16, followed by signed high 12-bit delta and duration.
struct ReferenceTrack {
    unsigned index=0, remaining=0;
    s32 delta=0;
    s32 advance(const std::vector<s16>& words) {
        if (remaining) { --remaining; return delta; }
        if (!index) delta=s32(words[0])*16;
        else {
            const unsigned word=u16(words[index]);
            const int signedWord=word>=32768?int(word)-65536:int(word);
            delta=signedWord-int(word%16);
            remaining=word%16?word%16-1:0;
        }
        index=(index+1)%words.size();
        return delta;
    }
};
struct ReferenceBone { std::array<ReferenceTrack,3> tracks{}; std::array<s32,3> scale{}, quarter{}; };
static unsigned be(const std::vector<unsigned char>& data,unsigned at,unsigned size) {
    unsigned value=0;
    while(size--) value=(value<<8)|data.at(at++);
    return value;
}
int main(int argc,char** argv) {
    if(argc!=2){std::fputs("Pass extracted KURAGE.MCB\n",stderr);return 2;}
    std::ifstream input(argv[1],std::ios::binary);
    const std::vector<unsigned char> data((std::istreambuf_iterator<char>(input)),{});
    assert(data.size()==37108);
    const unsigned offset=be(data,0xE0,4);
    assert(offset==0x4100 && be(data,offset,2)==0x3D);
    const unsigned bones=be(data,offset+2,2), frames=be(data,offset+4,2);
    assert(bones==24 && frames==73);
    Animation animation;animation.m4_numFrames=frames;animation.m8_trackHeader.resize(bones);
    const unsigned header=offset+be(data,offset+8,4);
    for(unsigned bone=0;bone<bones;++bone)for(unsigned axis=6;axis<9;++axis){
        const unsigned row=header+bone*56;
        auto& track=animation.m8_trackHeader[bone];
        const unsigned count=be(data,row+axis*2,2), start=offset+be(data,row+20+axis*4,4);
        track.m0_tracksLength[axis]=u16(count);
        for(unsigned i=0;i<count;++i)track.m14_trackData[axis].push_back(s16(be(data,start+i*2,2)));
    }
    s_3dModel model;model.m12_numBones=bones;model.m30_pCurrentAnimation=&animation;model.m2C_poseData.resize(bones);
    std::vector<ReferenceBone> reference(bones);
    for(unsigned cycle=0;cycle<3;++cycle)for(unsigned frame=0;frame<frames;++frame){
        model.m10_currentAnimationFrame=frame;
        modelMode5_scale(&model);
        for(unsigned bone=0;bone<bones;++bone)for(unsigned axis=0;axis<3;++axis){
            auto& r=reference[bone];const auto& words=animation.m8_trackHeader[bone].m14_trackData[6+axis];
            if(!frame)r.scale[axis]=r.tracks[axis].advance(words);
            else r.scale[axis]+=r.quarter[axis];
            if(frame%4==0 && frame+1<frames)r.quarter[axis]=r.tracks[axis].advance(words)/4;
            assert(model.m2C_poseData[bone].m18_scale[axis]==r.scale[axis]);
            assert(model.m2C_poseData[bone].m3C_halfScale[axis]==r.quarter[axis]);
        }
        if(cycle==0 && frame==0){
            assert(model.m2C_poseData[2].m18_scale[2]==0);
            assert(model.m2C_poseData[6].m18_scale[1]==51104);
            assert(model.m2C_poseData[1].m3C_halfScale[0]==1424);
        }
    }
    std::puts("PASS native mode-5 scale: 24 bones x 3 axes x 73 frames x 3 loops; signed deltas, zero scale, first frame and last frame");
}
