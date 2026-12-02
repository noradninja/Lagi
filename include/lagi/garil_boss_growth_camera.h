#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace lagi {
using BossGrowthCameraVec=std::array<std::int32_t,3>;
struct BossGrowthCameraTrack {
    std::size_t eye{},target{},roll{};
    std::uint16_t frames{},flags{};
};
struct BossGrowthCameraSample {
    BossGrowthCameraVec eyeOffset{},targetOffset{};
    std::int32_t roll{};
};
inline bool bossGrowthRange(std::size_t size,std::size_t offset,std::size_t length) {
    return offset<=size && length<=size-offset;
}
inline std::uint16_t bossGrowthRead16(const std::uint8_t* p) {
    return std::uint16_t((std::uint16_t(p[0])<<8)|p[1]);
}
inline std::uint32_t bossGrowthRead32(const std::uint8_t* p) {
    return (std::uint32_t(bossGrowthRead16(p))<<16)|bossGrowthRead16(p+2);
}
inline std::int32_t bossGrowthSigned16(const std::uint8_t* p) {
    const auto bits=bossGrowthRead16(p);
    return bits<0x8000u?std::int32_t(bits):std::int32_t(bits)-0x10000;
}
// Original 0605F6EC resolves the descriptor at a bundle-table byte
// offset, not an ordinal. MDLCHG.MCB's only used descriptor is key 4.
// Support this original format only: all three tracks, mode0 vectors.
inline bool readBossGrowthCamera(const std::uint8_t* data,std::size_t size,
    std::uint16_t key,BossGrowthCameraTrack& out) {
    out={};
    if(!data || key!=4 || !bossGrowthRange(size,key,4))return false;
    const auto descriptor=bossGrowthRead32(data+key);
    if(!bossGrowthRange(size,descriptor,16))return false;
    const auto* p=data+descriptor;
    BossGrowthCameraTrack track{bossGrowthRead32(p),bossGrowthRead32(p+4),bossGrowthRead32(p+8),bossGrowthRead16(p+12),bossGrowthRead16(p+14)};
    if(!track.frames || track.flags!=0x78)return false;
    const auto vectors=std::size_t(track.frames)*6;
    if(!bossGrowthRange(size,track.eye,vectors)||!bossGrowthRange(size,track.target,vectors)||
       !bossGrowthRange(size,track.roll,std::size_t(track.frames)*2))return false;
    // Do not accept overlapping tracks or reinterpret header bytes as keys.
    if(track.eye<std::size_t(descriptor)+16 || track.target<track.eye+vectors || track.roll<track.target+vectors)return false;
    out=track;return true;
}
// 0605F0FE/0605F12C and 0605F5D8: signed 16-bit vector offsets
// times 16; roll times 65536. These are LOCAL track values, not world
// camera coordinates. The adapter must add the authored engine anchors.
inline bool sampleBossGrowthCamera(const std::uint8_t* data,std::size_t size,
    const BossGrowthCameraTrack& track,unsigned frame,BossGrowthCameraSample& out) {
    if(!data || frame>=track.frames || track.flags!=0x78)return false;
    const auto vectors=std::size_t(track.frames)*6;
    if(!bossGrowthRange(size,track.eye,vectors)||!bossGrowthRange(size,track.target,vectors)||
       !bossGrowthRange(size,track.roll,std::size_t(track.frames)*2))return false;
    for(unsigned axis=0;axis<3;++axis) {
        out.eyeOffset[axis]=bossGrowthSigned16(data+track.eye+frame*6+axis*2)*16;
        out.targetOffset[axis]=bossGrowthSigned16(data+track.target+frame*6+axis*2)*16;
    }
    out.roll=bossGrowthSigned16(data+track.roll+frame*2)*65536;
    return true;
}
}
