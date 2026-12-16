#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace lagi {
// One resolved color surface, with an exact dependency certificate.
// Padding differences are allowed to cause misses, never false hits.
template<class State,std::size_t Blocks>
class NativeRbgResolveReuse {
    static_assert(std::is_trivially_copyable_v<State>);
    std::array<unsigned char,sizeof(State)> state_{};
    std::array<std::uint32_t,Blocks> generations_{};
    std::array<int,3> offset_{};
    bool valid_=false,pending_=false;
public:
    void invalidate(){valid_=pending_=false;}
    bool matches(const State& state,const std::uint32_t* generations,
        const std::array<int,3>& offset) const {
        return valid_ && offset_==offset &&
            std::memcmp(state_.data(),&state,sizeof(State))==0 &&
            std::equal(generations_.begin(),generations_.end(),generations);
    }
    void stage(const State& state,const std::uint32_t* generations,
        const std::array<int,3>& offset) {
        valid_=false;pending_=true;
        std::memcpy(state_.data(),&state,sizeof(State));
        std::copy_n(generations,Blocks,generations_.begin());
        offset_=offset;
    }
    void retire(bool success) {
        if(pending_)valid_=success;
        else if(!success)valid_=false;
        pending_=false;
    }
};
}
