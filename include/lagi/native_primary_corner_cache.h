#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>
#include "lagi/lagi_corner_point_light.h"

namespace lagi {
// Cache acceptance and the rotated vector, not color or final Gouraud.
// Exact view, point parameters, basis and world bits are the full key.
class NativePrimaryCornerCache {
    struct State {
        std::array<std::int32_t,26> words{};
        std::uint64_t generation=0, frame=0;
        PreparedPointCornerBasis basis{};
        bool basisReady=false;
    };
    struct Entry {
        std::uint64_t generation=0, frame=0;
        std::array<std::uint32_t,3> position{};
        std::array<std::int16_t,3> vector{};
        bool accepted=false;
    };
    static constexpr unsigned kSets=4096;
    std::array<std::array<Entry,2>,kSets> entries_{};
    std::vector<State> states_;
    std::uint64_t frame_=0, generation_=0;
    static std::uint32_t hash(std::uint32_t slot,
        const std::array<std::uint32_t,3>& position) {
        std::uint32_t h=slot*0x9e3779b9u+0x85ebca6bu;
        for(auto v:position) h=(h^v)*0x85ebca6bu;
        h^=h>>16; h*=0x7feb352du; h^=h>>15;
        return h;
    }
public:
    unsigned hits=0, retainedHits=0, misses=0;
    void beginFrame(std::size_t stateCount) {
        ++frame_;
        if(states_.size()<stateCount) states_.resize(stateCount);
        hits=retainedHits=misses=0;
    }
    bool evaluate(std::uint32_t slot,const float world[3],
        const std::int32_t params[5],const std::int32_t view[12],
        const std::int32_t basis[9],const std::uint16_t color[3],
        AdditionalModelLight& out) {
        auto& state=states_[slot];
        if(state.frame!=frame_) {
            std::array<std::int32_t,26> key;
            std::copy_n(params,5,key.begin());
            std::copy_n(view,12,key.begin()+5);
            std::copy_n(basis,9,key.begin()+17);
            if(!state.generation || state.words!=key) {
                state.words=key;
                state.generation=++generation_;
                state.basisReady=false;
            }
            state.frame=frame_;
        }
        std::array<std::uint32_t,3> position;
        std::memcpy(position.data(),world,sizeof(position));
        auto& set=entries_[hash(slot,position)&(kSets-1u)];
        Entry* found=nullptr;
        for(auto& entry:set)
            if(entry.generation==state.generation && entry.position==position) {
                found=&entry;break;
            }
        if(found) {
            ++hits;
            retainedHits+=unsigned(found->frame!=frame_);
            found->frame=frame_;
        } else {
            ++misses;
            // Prefer an unused way, then the oldest frame.
            found=&set[0];
            if(!set[1].generation || set[1].frame<set[0].frame) found=&set[1];
            if(!state.basisReady) {
                state.basis=prepare_point_corner_basis(basis,view);
                state.basisReady=true;
            }
            std::int32_t matrix[12];
            prepare_point_corner_matrix(world,view,matrix);
            AdditionalModelLight fresh{};
            found->accepted=evaluate_point_at_corner_prepared_basis(
                matrix,params,color,state.basis,fresh);
            std::copy_n(fresh.vector,3,found->vector.begin());
            found->generation=state.generation;
            found->position=position;
            found->frame=frame_;
        }
        out={};
        if(!found->accepted) return false;
        out.active=true;
        std::copy_n(found->vector.begin(),3,out.vector);
        std::copy_n(color,3,out.color);
        return true;
    }
};
}
