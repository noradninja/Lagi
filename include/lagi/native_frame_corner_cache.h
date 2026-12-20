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
#if LAGI_NATIVE_TEMPORAL_POINT
        std::int32_t rounded[3]{};
#endif
        AdditionalModelLight result{};
        bool accepted=false;
    };
    struct Basis {
#if LAGI_NATIVE_TEMPORAL_POINT
        // Only the transform persists. Fire range can change every frame.
        std::int32_t view[12]{};
        bool unchanged=false;
#endif
        std::uint32_t frame=0;
        PreparedPointCornerBasis value{};
#if LAGI_NATIVE_POINT_VIEW_REUSE && LAGI_NATIVE_POINT_IDENTITY_EVAL
        bool commonView=false;
#endif
    };
#if LAGI_NATIVE_POINT_VIEW_REUSE && LAGI_NATIVE_POINT_IDENTITY_EVAL
    // A second, smaller cache holds only the exact rounded position.
    // One common captured view per traversal. Different views bypass it.
    struct ViewPosition {
        std::uint32_t frame=0;
        std::array<std::uint32_t,3> world{};
        std::array<std::int32_t,3> position{};
    };
    std::array<ViewPosition,4096> positions_{};
    std::array<std::int32_t,12> commonView_{};
    bool commonViewReady_=false;
#endif
    std::array<Entry,8192> entries_{};
    std::vector<Basis> bases_;
    std::uint32_t frame_=0;
public:
    unsigned hits=0, misses=0;
#if LAGI_NATIVE_TEMPORAL_POINT
    unsigned previousHits=0;
#endif
#if LAGI_NATIVE_POINT_VIEW_REUSE && LAGI_NATIVE_POINT_IDENTITY_EVAL
    unsigned viewHits=0,viewMisses=0,viewBypasses=0;
#endif
    void beginFrame(std::size_t count) {
        if(++frame_==0) {
            for(auto& e:entries_) e.frame=0;
            for(auto& b:bases_) b.frame=0;
#if LAGI_NATIVE_POINT_VIEW_REUSE && LAGI_NATIVE_POINT_IDENTITY_EVAL
            for(auto& p:positions_) p.frame=0;
#endif
            frame_=1;
        }
        bases_.resize(count);
        hits=misses=0;
#if LAGI_NATIVE_TEMPORAL_POINT
        previousHits=0;
#endif
#if LAGI_NATIVE_POINT_VIEW_REUSE && LAGI_NATIVE_POINT_IDENTITY_EVAL
        commonViewReady_=false;
        viewHits=viewMisses=viewBypasses=0;
#endif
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
#if LAGI_NATIVE_TEMPORAL_POINT
                b.unchanged=frame_>1 && b.frame==frame_-1 &&
                    !std::memcmp(b.view,view,sizeof b.view);
                if(!b.unchanged)std::memcpy(b.view,view,sizeof b.view);
#endif
                b.value=prepare_point_corner_basis(basis,view);
#if LAGI_NATIVE_POINT_VIEW_REUSE && LAGI_NATIVE_POINT_IDENTITY_EVAL
                if(!commonViewReady_) {
                    std::copy_n(view,12,commonView_.begin());
                    commonViewReady_=true;
                }
                b.commonView=std::equal(commonView_.begin(),commonView_.end(),view);
#endif
                b.frame=frame_;
            }
            e.result={};
#if LAGI_NATIVE_POINT_IDENTITY_EVAL
            std::int32_t position[3];
#if LAGI_NATIVE_POINT_VIEW_REUSE
            if(b.commonView) {
                std::uint32_t vh=0x9e3779b9u;
                for(auto v:bits) vh=(vh^v)*0x85ebca6bu;
                vh^=vh>>16; vh*=0x7feb352du; vh^=vh>>15;
                auto& p=positions_[vh&(positions_.size()-1)];
                if(p.frame==frame_ && p.world==bits) {
                    ++viewHits;
                    std::copy(p.position.begin(),p.position.end(),position);
                } else {
                    ++viewMisses;
                    native_corner_view_position(world,view,position);
                    std::copy_n(position,3,p.position.begin());
                    p.world=bits;
                    p.frame=frame_;
                }
            } else {
                ++viewBypasses;
                native_corner_view_position(world,view,position);
            }
#elif LAGI_NATIVE_TEMPORAL_POINT
            if(b.unchanged && e.frame==frame_-1 && e.slot==slot && e.position==bits) {
                ++previousHits;
                std::copy_n(e.rounded,3,position);
            } else {
                native_corner_view_position(world,view,position);
                std::copy_n(position,3,e.rounded);
            }
#else
            native_corner_view_position(world,view,position);
#endif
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
