#include "lagi/guest_memory.h"
#include <algorithm>
#include <utility>

namespace lagi::guest {
namespace {
constexpr std::uint64_t address_end = 0x1'0000'0000ull;
bool valid_width(unsigned width) noexcept {
    return width == 1 || width == 2 || width == 4;
}
bool valid_span(std::uint32_t address, std::size_t size) noexcept {
    return size != 0 && size <= address_end - std::uint64_t(address);
}
std::uint32_t load_be(const std::uint8_t* p, unsigned width) noexcept {
    std::uint32_t value = 0;
    for (unsigned i = 0; i < width; ++i)
        value = (value << 8) | p[i];
    return value;
}
}

Memory::Memory(Memory&& other) noexcept
    : regions_(std::move(other.regions_)), total_(std::exchange(other.total_,0)) {
    other.regions_.clear();
}
Memory& Memory::operator=(Memory&& other) noexcept {
    if(this!=&other) {
        regions_=std::move(other.regions_);
        total_=std::exchange(other.total_,0);
        other.regions_.clear();
    }
    return *this;
}
bool Memory::readable_span(std::uint32_t address,std::size_t size) const noexcept {
    return find(address,size)!=nullptr;
}
bool Memory::writable_span(std::uint32_t address,std::size_t size) const noexcept {
    const auto* r=find(address,size);
    return r && r->permission==Permission::read_write;
}

bool Memory::map(std::uint32_t base, std::size_t size, Permission permission,
                 const std::uint8_t* initial) {
    if (!valid_span(base,size) || regions_.size() >= max_regions ||
        size > max_bytes-total_ ||
        (permission != Permission::read_only &&
         permission != Permission::read_execute &&
         permission != Permission::read_write))
        return false;
    const auto end = std::uint64_t(base)+size;
    for (const auto& r : regions_) {
        if (std::uint64_t(base) < std::uint64_t(r.base)+r.bytes.size() &&
            std::uint64_t(r.base) < end)
            return false;
    }
    Region region{base,permission,std::vector<std::uint8_t>(size)};
    if (initial) std::copy_n(initial,size,region.bytes.begin());
    regions_.push_back(std::move(region));
    total_ += size;
    return true;
}

const Memory::Region* Memory::find(std::uint32_t address, std::size_t size) const noexcept {
    if (!valid_span(address,size)) return nullptr;
    for (const auto& r : regions_) {
        if (address < r.base) continue;
        const auto offset = std::uint64_t(address)-r.base;
        if (offset <= r.bytes.size() && size <= r.bytes.size()-offset)
            return &r;
    }
    return nullptr;
}
Memory::Region* Memory::find(std::uint32_t address, std::size_t size) noexcept {
    return const_cast<Region*>(std::as_const(*this).find(address,size));
}
Access Memory::read(std::uint32_t address, unsigned width, std::uint32_t& value) const noexcept {
    if (!valid_width(width)) return Access::invalid_width;
    if (address % width) return Access::unaligned;
    const auto* r = find(address,width);
    if (!r) return Access::unmapped;
    value = load_be(r->bytes.data()+(address-r->base),width);
    return Access::ok;
}
Access Memory::write(std::uint32_t address, unsigned width, std::uint32_t value) noexcept {
    if (!valid_width(width)) return Access::invalid_width;
    if (address % width) return Access::unaligned;
    auto* r = find(address,width);
    if (!r) return Access::unmapped;
    if (r->permission != Permission::read_write) return Access::denied;
    auto* out = r->bytes.data()+(address-r->base);
    for (unsigned i = width; i != 0; --i) {
        out[i-1] = static_cast<std::uint8_t>(value);
        value >>= 8;
    }
    return Access::ok;
}
Access Memory::fetch16(std::uint32_t address, std::uint16_t& instruction) const noexcept {
    if (address & 1u) return Access::unaligned;
    const auto* r = find(address,2);
    if (!r) return Access::unmapped;
    if (r->permission != Permission::read_execute) return Access::denied;
    instruction = static_cast<std::uint16_t>(load_be(r->bytes.data()+(address-r->base),2));
    return Access::ok;
}
Access Memory::read_bytes(std::uint32_t address, std::uint8_t* output, std::size_t size) const noexcept {
    if (!output) return Access::denied;
    const auto* r = find(address,size);
    if (!r) return Access::unmapped;
    std::copy_n(r->bytes.data()+(address-r->base),size,output);
    return Access::ok;
}
}
