#pragma once
#include "lagi/guest_host_only.h"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace lagi::guest {
enum class Access { ok, unmapped, denied, unaligned, invalid_width };
enum class Permission { read_only, read_execute, read_write };

// Private guest address space. Regions own copies of the supplied bytes;
// no host-native object or function pointer is mapped into guest RAM.
// Multi-byte accesses are big endian and must fit entirely in one region.
class Memory {
public:
    static constexpr std::size_t max_regions = 16;
    static constexpr std::size_t max_bytes = 4u * 1024u * 1024u;

    Memory() = default;
    Memory(const Memory&) = default;
    Memory& operator=(const Memory&) = default;
    Memory(Memory&& other) noexcept;
    Memory& operator=(Memory&& other) noexcept;

    // Null initial data zero-fills a region. Every region is readable.
    // Code is immutable; RAM is non-executable. Overlap/wrap are rejected.
    bool map(std::uint32_t base, std::size_t size, Permission permission,
             const std::uint8_t* initial = nullptr);

    Access read(std::uint32_t address, unsigned width, std::uint32_t& value) const noexcept;
    Access write(std::uint32_t address, unsigned width, std::uint32_t value) noexcept;
    Access fetch16(std::uint32_t address, std::uint16_t& instruction) const noexcept;
    Access read_bytes(std::uint32_t address, std::uint8_t* output, std::size_t size) const noexcept;

    bool readable_span(std::uint32_t address, std::size_t size) const noexcept;
    bool writable_span(std::uint32_t address, std::size_t size) const noexcept;
    std::size_t mapped_bytes() const noexcept { return total_; }
    std::size_t region_count() const noexcept { return regions_.size(); }

private:
    struct Region {
        std::uint32_t base;
        Permission permission;
        std::vector<std::uint8_t> bytes;
    };
    const Region* find(std::uint32_t address, std::size_t size) const noexcept;
    Region* find(std::uint32_t address, std::size_t size) noexcept;
    std::vector<Region> regions_;
    std::size_t total_ = 0;
};
}
