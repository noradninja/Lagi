#pragma once
#include "lagi/garil_boss_growth_bundle.h"
#include "lagi/garil_boss_growth_replacement.h"
#include <array>

namespace lagi {
// Staging-only owner for the preflighted replacement factory records. The
// existing bundle cache maps store non-owning pointers. Track every decoder
// allocation explicitly and destroy animations before the raw bundle.
// No publication to gDragonModel until the permanent ownership path exists.
template<class Bundle,class Node,class Pose,class Animation,class Retire>
class BossGrowthPreparedBundle {
public:
    BossGrowthPreparedBundle()=default;
    BossGrowthPreparedBundle(const BossGrowthPreparedBundle&)=delete;
    BossGrowthPreparedBundle& operator=(const BossGrowthPreparedBundle&)=delete;
    ~BossGrowthPreparedBundle(){reset();}
    bool prepare(const std::vector<std::uint8_t>& mcb,const std::vector<std::uint8_t>& cgb,
                 const BossGrowthReplacementKeys& keys){
        if(owner_.get())return false;
        BossGrowthReplacementInfo info;
        if(!preflightBossGrowthReplacement(mcb,cgb,keys,info))return false;
        if(!owner_.prepare(mcb,bossGrowthCanonicalTextureOffset/8,keys.body,keys.shadow,keys.pose,info.bones))return false;
        for(unsigned i=0;i<keys.animationCount;++i){
            auto* animation=owner_.get()->getAnimation(keys.firstAnimation+4*i);
            if(!animation || animation->m2_numBones!=info.bones){
                if(animation)animations_[i]=animation;
                reset();return false;
            }
            animations_[i]=animation;
        }
        info_=info;ready_=true;return true;
    }
    // Do not use this pointer to lazily decode any untracked keys. This is
    // private staged data, not an owner for arbitrary future morph/menu reads.
    Bundle* get()const{return ready_?owner_.get():nullptr;}
    const BossGrowthReplacementInfo& info()const{return info_;}
    void reset(){
        for(auto*& animation:animations_){delete animation;animation=nullptr;}
        owner_.reset();info_={};ready_=false;
    }
private:
    BossGrowthOwnedBundle<Bundle,Node,Pose,Retire> owner_;
    std::array<Animation*,18> animations_{};
    BossGrowthReplacementInfo info_{};
    bool ready_{};
};
}
