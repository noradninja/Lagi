#pragma once
#include "lagi/garil_boss_growth_replacement.h"
#include <cstring>
#include <utility>

namespace lagi {
// Synchronous engine-thread transaction. The caller must own the canonical
// VRAM window and keep it mapped until this object is destroyed. Snapshot
// only the bytes the authored CGB upload will overwrite. Never clear the
// untouched tail or write into the rider window at 0x16000.
template<class Invalidate>
class BossGrowthCanonicalTextureTransaction {
public:
    explicit BossGrowthCanonicalTextureTransaction(Invalidate invalidate):invalidate_(std::move(invalidate)){}
    BossGrowthCanonicalTextureTransaction(const BossGrowthCanonicalTextureTransaction&)=delete;
    BossGrowthCanonicalTextureTransaction& operator=(const BossGrowthCanonicalTextureTransaction&)=delete;
    ~BossGrowthCanonicalTextureTransaction(){rollback();}
    bool apply(std::uint8_t* window,std::size_t capacity,const std::vector<std::uint8_t>& cgb){
        if(used_ || !window || capacity<bossGrowthCanonicalTextureCapacity || cgb.empty() ||
           cgb.size()>bossGrowthCanonicalTextureCapacity)return false;
        // All host allocation precedes the first VRAM write.
        backup_.assign(window,window+cgb.size());
        window_=window;used_=true;
        std::memcpy(window_,cgb.data(),cgb.size());
        invalidate_(bossGrowthCanonicalTextureOffset,cgb.size());
        return true;
    }
    bool commit(){
        if(!window_)return false;
        window_=nullptr;backup_.clear();return true;
    }
    void rollback(){
        if(!window_)return;
        std::memcpy(window_,backup_.data(),backup_.size());
        invalidate_(bossGrowthCanonicalTextureOffset,backup_.size());
        window_=nullptr;backup_.clear();
    }
private:
    Invalidate invalidate_;
    std::vector<std::uint8_t> backup_;
    std::uint8_t* window_{};
    bool used_{};
};
}
