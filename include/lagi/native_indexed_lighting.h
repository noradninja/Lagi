#pragma once
#include "lagi/native_point_corner_exact.h"
#include <cstring>
#include <vector>

namespace lagi {
// One instance per replay traversal. The borrowed source array belongs
// to a published snapshot. Never keep an evaluated light across placements.
class IndexedPointBatch {
    static constexpr std::uint16_t empty=0xffffu;
    struct Job {
        float xyz[3];
        AdditionalModelLight light;
        bool accepted,used;
    };
    std::vector<std::uint16_t> map_;
    std::vector<Job> jobs_;
    const std::uint16_t* source_=nullptr;
    std::size_t first_=0,count_=0;
    std::uint32_t slot_=0;
    PreparedPointCornerBasis basis_{};
    const std::int32_t *params_=nullptr,*view_=nullptr;
    const std::uint16_t* color_=nullptr;
    bool sealed_=false;

    Job* index(std::size_t p,unsigned corner,const float* xyz,bool insert) {
        if(!source_ || p<first_ || p-first_>=count_ || corner>3)return nullptr;
        const auto offset=(p-first_)*6+(corner==3?5:corner);
        const auto prior=source_[offset];
        if(prior>offset || source_[prior]!=prior)return nullptr;
        auto& id=map_[prior];
        if(id!=empty) {
            auto& j=jobs_[id];
            return std::memcmp(j.xyz,xyz,sizeof(j.xyz))==0?&j:nullptr;
        }
        if(!insert || jobs_.size()>=empty)return nullptr;
        id=static_cast<std::uint16_t>(jobs_.size());
        jobs_.push_back({{xyz[0],xyz[1],xyz[2]},{},false,false});
        return &jobs_.back();
    }
    void evaluate(Job& j) const {
        std::int32_t position[3];
        native_corner_view_position(j.xyz,view_,position);
        j.accepted=evaluate_native_identity_corner(position,params_,color_,basis_,j.light);
    }
public:
    void clear(){
        source_=nullptr;params_=view_=nullptr;color_=nullptr;
        count_=0;jobs_.clear();sealed_=false;
    }
    bool begin(std::size_t first,std::size_t count,const std::vector<std::uint16_t>& source,
        std::uint32_t slot,const std::int32_t* params,const std::int32_t* view,
        const std::int32_t* basis,const std::uint16_t* color) {
        clear();
        if(!count || count>empty/6 || source.size()!=count*6)return false;
        first_=first;count_=count;source_=source.data();slot_=slot;
        params_=params;view_=view;color_=color;
        basis_=prepare_point_corner_basis(basis,view);
        map_.assign(source.size(),empty);
        return true;
    }
    bool matches(std::size_t p,std::uint32_t slot) const {
        return source_ && slot_==slot && p>=first_ && p-first_<count_;
    }
    bool queue(std::size_t p,unsigned corner,const float xyz[3]) {
        return !sealed_ && index(p,corner,xyz,true)!=nullptr;
    }
    void evaluateQueued() {
        for(auto& j:jobs_)evaluate(j);
        sealed_=true;
    }
    // In direct mode populate on first visible use. In queued mode only
    // read the dense evaluated array. A failed lookup uses the live kernel.
    bool lookup(std::size_t p,unsigned corner,std::uint32_t slot,const float xyz[3],
        AdditionalModelLight& out,bool& accepted,bool& reused) {
        if(!matches(p,slot))return false;
        auto* job=index(p,corner,xyz,!sealed_);
        if(!job)return false;
        reused=job->used;
        if(!sealed_ && !reused)evaluate(*job);
        job->used=true;
        accepted=job->accepted;
        out=job->light;
        return true;
    }
    std::size_t size()const{return jobs_.size();}
    std::size_t capacityBytes()const{return jobs_.capacity()*sizeof(Job)+map_.capacity()*sizeof(std::uint16_t);}
};
} // namespace lagi
