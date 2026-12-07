#pragma once
#include "lagi/garil_boss_growth_texture_layout.h"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace lagi {
constexpr std::size_t bossGrowthTextureCapacity=bossGrowthCanonicalTextureCapacity;
struct BossGrowthPaletteRange {std::size_t offset{},bytes{};};
// 0600B7E0..0600B814: offset in VDP1 units; count times eight
// LONGWORDS, not bytes. Each palette has sixteen 16-bit colors.
inline bool bossGrowthPaletteRange(std::uint32_t count,std::uint16_t offsetUnits,
    std::size_t sourceBytes,std::size_t liveBytes,BossGrowthPaletteRange& out) {
    out={};
    if(!count)return true;
    const auto offset=std::size_t(offsetUnits)*8;
    if(count>bossGrowthTextureCapacity/32)return false;
    const auto bytes=std::size_t(count)*32;
    if(offset>sourceBytes || bytes>sourceBytes-offset || offset>liveBytes || bytes>liveBytes-offset)return false;
    out={offset,bytes};return true;
}
inline bool prepareBossGrowthTexture(const std::vector<std::uint8_t>& source,
    const std::uint8_t* live,std::size_t liveBytes,std::uint32_t paletteCount,
    std::uint16_t paletteOffsetUnits,std::vector<std::uint8_t>& output) {
    if(!output.empty() || source.empty() || source.size()>bossGrowthTextureCapacity)return false;
    BossGrowthPaletteRange range;
    if(!bossGrowthPaletteRange(paletteCount,paletteOffsetUnits,source.size(),liveBytes,range) || (range.bytes && !live))return false;
    output=source;
    for(std::size_t i=0;i<range.bytes;++i)output[range.offset+i]=live[range.offset+i];
    return true;
}
// Saturn allocator splits a free block by taking a node from its pool.
// Do not call the existing allocator when a split would pop a null node.
template<class Allocator> bool bossGrowthTextureCanAllocate(const Allocator* allocator) {
    if(!allocator)return false;
    constexpr auto units=bossGrowthTextureCapacity/8;
    for(auto* block=allocator->m8_freeHead.m_0;block;block=block->m_0) {
        if(block->m6_size>=units)return block->m6_size==units || allocator->m4_nextNode!=nullptr;
    }
    return false;
}
}
