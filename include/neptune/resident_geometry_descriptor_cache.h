#pragma once

#include "neptune/geometry_resource_key.h"
#include "neptune/resident_geometry_dependencies.h"
#include <cstddef>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <utility>

namespace neptune {

// Retains exact CPU-side dependency descriptors for immutable, versioned
// model snapshots. The representation key includes the source revision and
// transform; weak ownership prevents a recycled producer address from
// inheriting an old descriptor. The descriptor is metadata only: GPU range
// liveness and certificate validation remain ResidentGeometryCache's job.
template<std::size_t MaxEntries=1024>
class ResidentGeometryDescriptorCache {
public:
    using Dependencies=ResidentGeometryDependencies;
    using Handle=std::shared_ptr<const Dependencies>;
    struct Stats {
        unsigned hits=0,builds=0,ownerRejects=0,invalidations=0,skipped=0,retired=0;
    };

    Handle find(const GeometryRepresentationKey& key,
        const std::weak_ptr<const void>& owner,std::uint64_t serial)
    {
        if(!key.valid() || owner.expired() || !serial) return {};
        const auto it=entries_.find(key);
        if(it==entries_.end()) return {};
        auto& entry=it->second;
        const bool sameOwner=!owner.owner_before(entry.owner) &&
            !entry.owner.owner_before(owner);
        if(!sameOwner || entry.owner.expired()) {
            ++stats_.ownerRejects;
            return {};
        }
        entry.lastUse=serial;
        ++stats_.hits;
        return entry.dependencies;
    }

    Handle store(const GeometryRepresentationKey& key,
        std::weak_ptr<const void> owner,Dependencies dependencies,
        std::uint64_t serial)
    {
        if(!key.valid() || owner.expired() || dependencies.empty() || !serial) {
            ++stats_.skipped;
            return {};
        }
        if(auto existing=find(key,owner,serial)) return existing;
        auto retained=std::make_shared<const Dependencies>(std::move(dependencies));
        if(entries_.size()>=MaxEntries) {
            ++stats_.skipped;
            return retained;
        }
        entries_.emplace(key,Entry{std::move(owner),retained,serial});
        ++stats_.builds;
        return retained;
    }

    bool discard(const GeometryRepresentationKey& key,
        const std::weak_ptr<const void>& owner)
    {
        const auto it=entries_.find(key);
        if(it==entries_.end()) return false;
        const bool sameOwner=!owner.owner_before(it->second.owner) &&
            !it->second.owner.owner_before(owner);
        if(!sameOwner) return false;
        entries_.erase(it);
        ++stats_.invalidations;
        return true;
    }

    void sweep(std::uint64_t serial,std::uint64_t maxIdle=600,
        unsigned maxRetire=32)
    {
        if(!serial) return;
        unsigned retired=0;
        for(auto it=entries_.begin();it!=entries_.end() && retired<maxRetire;) {
            if(it->second.owner.expired() ||
                (it->second.lastUse<serial && serial-it->second.lastUse>maxIdle)) {
                it=entries_.erase(it);
                ++retired;
                ++stats_.retired;
            } else ++it;
        }
    }

    std::size_t size() const noexcept { return entries_.size(); }
    const Stats& stats() const noexcept { return stats_; }
    void resetStats() noexcept { stats_={}; }
    void clear() { entries_.clear();stats_={}; }

private:
    struct Entry {
        std::weak_ptr<const void> owner;
        Handle dependencies;
        std::uint64_t lastUse=0;
    };
    std::unordered_map<GeometryRepresentationKey,Entry,
        GeometryRepresentationKeyHash> entries_;
    Stats stats_{};
};

} // namespace neptune
