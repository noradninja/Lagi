#pragma once
#include <cstdint>
#include <map>
#include <utility>

namespace lagi {

// For immutable, process-lifetime overlay images. Native tasks borrow the
// stored Value object itself, so inserting another resource must not relocate
// it. The owning image identity is part of the key; equal Saturn offsets in
// different files are not interchangeable. No eviction while tasks borrow.
// Access is on the owning runtime thread, as with the existing overlay readers.
template<class Image, class Value>
class StableOverlayResourceCache {
    std::map<const Image*, std::map<std::uint32_t, Value>> images_;

public:
    StableOverlayResourceCache() = default;
    StableOverlayResourceCache(const StableOverlayResourceCache&) = delete;
    StableOverlayResourceCache& operator=(const StableOverlayResourceCache&) = delete;

    template<class Load>
    const Value& get(const Image* image, std::uint32_t address, Load&& load) {
        auto& records = images_[image];
        auto found = records.find(address);
        if (found == records.end())
            found = records.emplace(address, std::forward<Load>(load)()).first;
        return found->second;
    }
};

} // namespace lagi
