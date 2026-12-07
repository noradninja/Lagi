#include "lagi/native_boss_growth_texture.h"
#include "kernel/vdp1Allocator.h"
#include "lagi/native_texture_cache_compat.h"
#include "VDP1.h"
#include <cstring>
void vdp1Free(u8*);

lagi::BossGrowthTextureLease::~BossGrowthTextureLease(){reset();}
bool lagi::BossGrowthTextureLease::prepare(const std::vector<std::uint8_t>& currentCgb,unsigned level) {
    if(valid() || level>=5 || !bossGrowthTextureCanAllocate(vdp1AllocatorHead))return false;
    // Check the actual first-fit block before allocation. Address units are
    // eight bytes; keep the temporary lease outside the canonical dragon.
    constexpr unsigned units=unsigned(bossGrowthTextureCapacity/8);
    auto* owner=vdp1AllocatorHead;
    for(auto* block=owner->m8_freeHead.m_0;block;block=block->m_0) {
        if(block->m6_size<units)continue;
        const unsigned end=unsigned(block->m4_vdp1Memory)+block->m6_size;
        if(end>0x10000u || end-units<0x18800u/8u)return false;
        break;
    }
    const auto& row=gDragonMorphDataPerLevel[level];
    std::vector<std::uint8_t> image;
    if(!prepareBossGrowthTexture(currentCgb,getVdp1Pointer(0x25C12000),
        bossGrowthTextureCapacity,row.m0_numMCBEntries,row.m_m8[0].m6_textureOffset,image))return false;
    auto* allocation=vdp1Allocate(unsigned(bossGrowthTextureCapacity));
    if(!allocation)return false;
    owner_=owner;allocation_=allocation;units_=allocation->m4_vdp1Memory;
    const unsigned offset=unsigned(units_)*8;
    std::memcpy(getVdp1Pointer(0x25C00000+offset),image.data(),image.size());
    invalidateVdp1TextureRange(offset,unsigned(image.size()));
    return true;
}
void lagi::BossGrowthTextureLease::reset() {
    if(!allocation_)return;
    // The allocator may have been removed by battle-overlay teardown.
    // Never dereference its stale nodes. Normal release occurs before
    // teardown and the existing guarded vdp1Free handles the live owner.
    for(auto* owner=vdp1AllocatorHead;owner;owner=owner->m0_nextAllocator) {
        if(owner!=owner_)continue;
        if(allocation_->m4_vdp1Memory==units_ && allocation_->m6_size==bossGrowthTextureCapacity/8)
            vdp1Free(reinterpret_cast<u8*>(allocation_));
        break;
    }
    owner_=nullptr;allocation_=nullptr;units_=0;
}
