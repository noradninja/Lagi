#pragma once
#include <cstdint>

namespace lagi {
// Preserve the published Saturn accumulator words. Addition and multiplication
// intentionally wrap modulo 2^32 before extracting the unsigned high word.
// Low six bits are ignored by Azel's reference rotation renderer; truncating
// the start is also index-equivalent when both increments are multiples of 64.
struct RbgFixedCoefficient {
    std::uint32_t start{},line{},dot{};
    bool valid=false;
};
constexpr RbgFixedCoefficient captureRbgFixedCoefficient(std::uint32_t start,
    std::uint32_t line,std::uint32_t dot) {
    return {start&0xffffffc0u,line&0xffffffc0u,dot&0xffffffc0u,true};
}
constexpr unsigned rbgFixedCoefficientIndex(const RbgFixedCoefficient& c,
    unsigned y,int x) {
    const std::uint32_t accum=c.start+c.line*std::uint32_t(y)+c.dot*std::uint32_t(x);
    return accum>>16;
}
// Match Azel's raw renderer: KTAOF is used for scanline-constant data;
// per-dot data addresses the coefficient table directly. VRAM wraps at 512 KiB.
constexpr unsigned rbgFixedCoefficientAddress(const RbgFixedCoefficient& c,
    unsigned base,unsigned size,unsigned y,int x) {
    return ((c.dot?0u:base)+rbgFixedCoefficientIndex(c,y,x)*size)&0x7ffffu;
}
} // namespace lagi
