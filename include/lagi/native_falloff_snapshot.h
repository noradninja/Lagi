#pragma once
#include <array>
#include <cstdint>
#include <memory>

namespace lagi {
using NativeFalloffTable = std::array<std::array<std::int16_t,3>,32>;
using NativeFalloffSnapshot = std::shared_ptr<const NativeFalloffTable>;

// Game-thread owner. Only immutable shared snapshots cross the frame boundary.
class NativeFalloffPublisher {
public:
    void publish(const std::int16_t (&native)[32][4]) {
        NativeFalloffTable next{};
        for(unsigned i=0;i<32;++i)
            for(unsigned c=0;c<3;++c) next[i][c]=native[i][c];
        if(!current_ || *current_!=next)
            current_=std::make_shared<const NativeFalloffTable>(next);
    }
    void clear() { current_.reset(); }
    const NativeFalloffSnapshot& current() const { return current_; }
private:
    NativeFalloffSnapshot current_;
};

// Callers retain their existing depth-index and static RGB-anchor evaluation.
// Select the authored signed row directly; no interpolation or padding reads.
inline const std::int16_t* native_falloff_row(
    const NativeFalloffSnapshot& snapshot,
    const std::int16_t (&staticTable)[32][3], unsigned index) {
    return snapshot ? (*snapshot)[index].data() : staticTable[index];
}
}
