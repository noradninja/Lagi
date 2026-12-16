#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>
#include "lagi/native_point_corner_exact.h"

namespace lagi {
// Frame-local: light slots are immutable during a lighting traversal.
class NativeFrameCornerCache {
    struct Entry {
        std::uint32_t frame=0, slot=0;
        std::array<std::uint32_t,3> position{};
        AdditionalModelLight result{};
        bool accepted=false;
    };
    struct Basis {
        std::uint32_t frame=0;
        PreparedPointCornerBasis value{};
    };
    std::array<Entry,8192> entries_{};
    std::vector<Basis> bases_;
    std::uint32_t frame_=0;
public:
    unsigned hits=0, misses=0;
    void beginFrame(std::size_t count) {
        if(++frame_==0) {
            for(auto& e:entries_) e.frame=0;
            for(auto& b:bases_) b.frame=0;
            frame_=1;
        }
        bases_.resize(count);
        hits=misses=0;
    }
    bool evaluate(std::uint32_t slot,const float world[3],
        const std::int32_t params[5],const std::int32_t view[12],
        const std::int32_t basis[9],const std::uint16_t color[3],
        AdditionalModelLight& out) {
        std::array<std::uint32_t,3> bits;
        std::memcpy(bits.data(),world,sizeof(bits));
        std::uint32_t h=slot*0x9e3779b9u;
        for(auto v:bits) h=(h^v)*0x85ebca6bu;
        h^=h>>16; h*=0x7feb352du; h^=h>>15;
        auto& e=entries_[h&(entries_.size()-1)];
        if(e.frame==frame_ && e.slot==slot && e.position==bits) {
            ++hits;
        } else {
            ++misses;
            auto& b=bases_[slot];
            if(b.frame!=frame_) {
                b.value=prepare_point_corner_basis(basis,view);
                b.frame=frame_;
            }
            e.result={};
#if LAGI_NATIVE_POINT_IDENTITY_EVAL
            std::int32_t position[3];
            native_corner_view_position(world,view,position);
            e.accepted=evaluate_native_identity_corner(position,params,color,b.value,e.result);
#else
            std::int32_t matrix[12];
            prepare_point_corner_matrix(world,view,matrix);
            e.accepted=evaluate_point_at_corner_prepared_basis(
                matrix,params,color,b.value,e.result);
#endif
            e.frame=frame_; e.slot=slot; e.position=bits;
        }
        out=e.result;
        return e.accepted;
    }
};
}
