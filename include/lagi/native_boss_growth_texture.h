#pragma once
#include "lagi/garil_boss_growth_texture.h"
struct s_vdp1Allocator;
struct s_vdp1AllocationNode;
namespace lagi {
// Scope to one live battle overlay. The owning growth context MUST detach
// its temporary model and retire cached meshes before destroying this lease.
class BossGrowthTextureLease {
public:
    BossGrowthTextureLease()=default;
    BossGrowthTextureLease(const BossGrowthTextureLease&)=delete;
    BossGrowthTextureLease& operator=(const BossGrowthTextureLease&)=delete;
    ~BossGrowthTextureLease();
    bool prepare(const std::vector<std::uint8_t>& currentCgb,unsigned level);
    void reset();
    bool valid() const {return allocation_!=nullptr;}
    std::uint16_t vdp1Units() const {return units_;}
private:
    s_vdp1Allocator* owner_{};
    s_vdp1AllocationNode* allocation_{};
    std::uint16_t units_{};
};
}
