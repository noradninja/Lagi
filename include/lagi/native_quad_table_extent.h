#pragma once
#include <cstddef>
#include <cstdint>
#include <limits>

namespace lagi {

enum class QuadTableStatus {
    valid,
    missing_image,
    outside_image,
    truncated_record,
    frame_index_limit,
    address_range
};

struct QuadTableExtent {
    QuadTableStatus status;
    unsigned frames = 0;
    unsigned cycle_ticks = 0;
    constexpr bool valid() const noexcept { return status == QuadTableStatus::valid; }
};

inline constexpr std::size_t quad_record_bytes = 0x1c;
// The existing animated-quad state stores the current frame in an 8-bit index.
inline constexpr unsigned quad_frame_capacity = 256;

// Validate the loaded immutable storage before handing it to the existing
// native decoder. Do not interpret materials, change delays, reconstruct
// resource data, or guess a terminal frame. Address arithmetic stays
// widened until proven representable by sSaturnPtr's signed offset field.
inline QuadTableExtent inspect_quad_table(const std::uint8_t* bytes, std::size_t size,
                                          std::uint32_t base, std::uint32_t address) noexcept {
    if (!bytes || !size) return {QuadTableStatus::missing_image};
    if (address < base || std::uint64_t(address)-base >= size)
        return {QuadTableStatus::outside_image};
    auto offset = std::size_t(std::uint64_t(address)-base);
    unsigned ticks = 0;
    for (unsigned frame = 0; frame < quad_frame_capacity; ++frame) {
        if (size-offset < quad_record_bytes)
            return {QuadTableStatus::truncated_record};
        const auto last = std::uint64_t(address) + std::uint64_t(frame)*quad_record_bytes + quad_record_bytes-1;
        if (last > std::uint64_t(std::numeric_limits<std::int32_t>::max()))
            return {QuadTableStatus::address_range};
        ticks += unsigned(bytes[offset+1])+1;
        if (bytes[offset] == 1)
            return {QuadTableStatus::valid, frame+1, ticks};
        offset += quad_record_bytes;
    }
    return {QuadTableStatus::frame_index_limit};
}

} // namespace lagi
