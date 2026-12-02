#pragma once
#include <cstdint>
#include <memory>
#include <vector>

namespace lagi {
// s_fileBundle::readNode allocates each node/mesh independently. The
// wrapper's cache maps do not own their pointer values. Only use this
// owner for private bundles with exactly the tracked hierarchy/pose keys.
template<class Bundle,class Node,class Pose,class Retire>
class BossGrowthOwnedBundle {
public:
    BossGrowthOwnedBundle()=default;
    BossGrowthOwnedBundle(const BossGrowthOwnedBundle&)=delete;
    BossGrowthOwnedBundle& operator=(const BossGrowthOwnedBundle&)=delete;
    ~BossGrowthOwnedBundle(){reset();}
    bool prepare(const std::vector<std::uint8_t>& bytes,unsigned textureUnits,
        unsigned bodyKey,unsigned shadowKey,unsigned poseKey=0,unsigned bones=0) {
        if(bundle_ || bytes.empty() || !bodyKey || !shadowKey || bodyKey==shadowKey || bool(poseKey)!=bool(bones))return false;
        raw_=bytes;
        bundle_.reset(new Bundle(raw_.data()));
        if(textureUnits)bundle_->setPatchFilePointers(textureUnits);
        body_=bundle_->getModelHierarchy(bodyKey);
        if(!body_){reset();return false;}
        shadow_=bundle_->getModelHierarchy(shadowKey);
        if(!shadow_ || shadow_==body_){reset();return false;}
        if(poseKey) {
            pose_=bundle_->getStaticPose(poseKey,bones);
            if(!pose_){reset();return false;}
        }
        return true;
    }
    Bundle* get() const {return bundle_.get();}
    // Caller must unbind every draw/model borrower before reset. Never
    // pass the canonical dragon bundle to this owner.
    void reset() {
        if(shadow_==body_)shadow_=nullptr;
        destroyTree(body_);destroyTree(shadow_);body_=shadow_=nullptr;
        delete pose_;pose_=nullptr;
        bundle_.reset();raw_.clear();
    }
private:
    static void destroyTree(Node* node) {
        while(node) {
            auto* next=node->m8_nextNode;
            destroyTree(node->m4_subNode);
            if(node->m0_3dModel){Retire{}(node->m0_3dModel);delete node->m0_3dModel;}
            delete node;node=next;
        }
    }
    std::vector<std::uint8_t> raw_;
    std::unique_ptr<Bundle> bundle_;
    Node *body_{},*shadow_{};
    Pose* pose_{};
};
}
