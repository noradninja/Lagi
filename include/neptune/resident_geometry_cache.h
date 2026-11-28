#pragma once
#include "neptune/geometry_arena.h"
#include "neptune/geometry_payload_revision.h"
#include "neptune/resident_geometry_dependencies.h"
#include "neptune/geometry_resource_key.h"
#include <cstring>
#include <memory>
#include <unordered_map>
#include <utility>

namespace neptune {

// Validation-stage immutable payload cache. A representation key narrows
// lookup, but exact canonical bytes are authoritative until every baked UV
// dependency has a producer revision. Never overwrite a resident range.
template<std::size_t MaxRanges=4096, std::size_t MaxEntries=1024>
class ResidentGeometryCache {
public:
    using Arena=GeometryArena<MaxRanges>;
    using Range=typename Arena::Range;
    struct Stats {
        unsigned hits=0, uploads=0, mismatches=0, skipped=0, retired=0;
        unsigned proofHits=0, audits=0, proofFaults=0;
        unsigned certifiedHits=0, certificates=0, certificateRejects=0;
        std::uint64_t comparedBytes=0, uploadedBytes=0, avoidedCompareBytes=0;
    };
    Range acquire(Arena& arena, unsigned char* base,
        const GeometryRepresentationKey& key, std::weak_ptr<const void> owner,
        const void* source, std::size_t bytes, std::uint64_t serial,
        GeometryPayloadProof proof={}, bool audit=false)
    {
        if (!base || !key.valid() || owner.expired() || !source || !bytes ||
            bytes>arena.capacity() || !serial) {
            ++stats_.skipped;
            return {};
        }
        auto it=entries_.find(key);
        if(it!=entries_.end()) {
            const bool sameOwner=!owner.owner_before(it->second.owner) &&
                !it->second.owner.owner_before(owner);
            const auto range=it->second.range;
            if(sameOwner && !it->second.owner.expired() && range.bytes==bytes) {
                const bool trusted=!proofFailed_ && proof && proof==it->second.proof;
                bool matches=false;
                if(trusted && !audit) {
                    matches=true;
                    ++stats_.proofHits;
                    stats_.avoidedCompareBytes+=bytes;
                } else {
                    stats_.comparedBytes+=bytes;
                    if(trusted) ++stats_.audits;
                    matches=std::memcmp(base+range.offset,source,bytes)==0;
                    if(trusted && !matches) {
                        ++stats_.proofFaults;
                        proofFailed_=true; // Never trust another proof in this arena.
                    }
                }
                if(matches) {
                    if(!arena.markUsed(range,serial)) {
                        ++stats_.skipped;
                        return {};
                    }
                    it->second.lastUse=serial;
                    it->second.proof=proof;
                    ++stats_.hits;
                    return range;
                }
                ++stats_.mismatches;
            }
            // A changed payload is a new immutable allocation, even if the
            // old range was selected by a previous instance this transaction.
            if(!arena.retire(range)) {
                ++stats_.skipped;
                return {};
            }
            entries_.erase(it);
            ++stats_.retired;
        }
        if(entries_.size()>=MaxEntries) { ++stats_.skipped; return {}; }
        auto range=arena.allocate(bytes,64u);
        if(!range) { ++stats_.skipped; return {}; }
        std::memcpy(base+range.offset,source,bytes);
        if(!arena.markUsed(range,serial)) {
            arena.retire(range);
            ++stats_.skipped;
            return {};
        }
        entries_.emplace(key,Entry{range,std::move(owner),serial,proof,{}});
        ++stats_.uploads;
        stats_.uploadedBytes+=bytes;
        return range;
    }

    // Preflight before canonical XYZ generation. Compare CPU-side inputs
    // exactly; neither flattened slot identity nor a hash is sufficient.
    // Never expose an address before marking the range used by this scene.
    Range findCertified(Arena& arena,const GeometryRepresentationKey& key,
        const std::weak_ptr<const void>& owner,const ResidentGeometryDependencies& deps,
        std::size_t bytes,std::uint64_t serial)
    {
        return findCertified(arena,key,owner,deps.size(),bytes,serial,
            [&](std::size_t i,const ResidentQuadDependency& expected) {
                return deps[i]==expected;
            });
    }

    template<class MatchesQuad>
    Range findCertified(Arena& arena,const GeometryRepresentationKey& key,
        const std::weak_ptr<const void>& owner,std::size_t count,
        std::size_t bytes,std::uint64_t serial,MatchesQuad matchesQuad)
    {
        if(proofFailed_ || certificateFailed_ || !key.valid() || owner.expired() ||
            !count || !serial) return {};
        auto it=entries_.find(key);
        if(it==entries_.end()) return {};
        auto& e=it->second;
        if(e.owner.expired() || owner.owner_before(e.owner) ||
            e.owner.owner_before(owner) || e.range.bytes!=bytes ||
            e.dependencies.size()!=count) return {};
        for(std::size_t i=0;i<count;++i)
            if(!matchesQuad(i,e.dependencies[i])) return {};
        if(!arena.markUsed(e.range,serial)) return {};
        e.lastUse=serial;
        ++stats_.certifiedHits;
        return e.range;
    }

    // Certify only a live range returned by acquire, after the canonical
    // route has established its bytes. Do not let a stale Range ID attach
    // dependencies to a replacement allocation.
    template<class Fill>
    bool certify(const GeometryRepresentationKey& key,Range range,
        const unsigned char* base,const ResidentGeometryDependencies& deps,Fill fill)
    {
        if(proofFailed_ || certificateFailed_ || !base || deps.empty()) return false;
        auto it=entries_.find(key);
        if(it==entries_.end() || it->second.range.id!=range.id ||
            it->second.range.offset!=range.offset ||
            it->second.range.bytes!=range.bytes) return false;
        auto& e=it->second;
        if(e.dependencies==deps) return true;
        const auto* vertices=reinterpret_cast<const SubdivisionGeometryVertex*>(base+range.offset);
        if(!verifyResidentDependencies(deps,vertices,range.bytes,fill)) {
            ++stats_.certificateRejects;
            // An unsupported representation stays canonical. A failed
            // certificate does not invalidate unrelated certified ranges.
            return false;
        }
        e.dependencies=deps;
        ++stats_.certificates;
        return true;
    }
    bool certificateFailed() const noexcept { return certificateFailed_; }
    void disableCertificates() noexcept { certificateFailed_=true; }

    // Periodic bounded admission pressure relief. Current transaction
    // ranges are pinned even if producer ownership has already ended.
    void sweep(Arena& arena, std::uint64_t serial,
        std::uint64_t maxIdle=600, unsigned maxRetire=32)
    {
        if(!serial) return;
        unsigned count=0;
        for(auto it=entries_.begin();it!=entries_.end() && count<maxRetire;) {
            const auto& entry=it->second;
            if(entry.lastUse<serial &&
                (entry.owner.expired() || serial-entry.lastUse>maxIdle) &&
                arena.retire(entry.range)) {
                it=entries_.erase(it);
                ++stats_.retired;
                ++count;
            } else ++it;
        }
    }
    std::size_t size() const noexcept { return entries_.size(); }
    const Stats& stats() const noexcept { return stats_; }
    void resetStats() noexcept { stats_={}; }
    // Only after the consuming GPU context has been destroyed. The owner
    // then resets the entire arena; never use this as a live eviction API.
    bool proofFailed() const noexcept { return proofFailed_; }
    void abandonAfterContextDestruction() { entries_.clear(); stats_={}; proofFailed_=false; certificateFailed_=false; }

private:
    struct Entry {
        Range range;
        std::weak_ptr<const void> owner;
        std::uint64_t lastUse;
        GeometryPayloadProof proof;
        ResidentGeometryDependencies dependencies;
    };
    std::unordered_map<GeometryRepresentationKey,Entry,
        GeometryRepresentationKeyHash> entries_;
    Stats stats_{};
    bool proofFailed_=false, certificateFailed_=false;
};
} // namespace neptune
