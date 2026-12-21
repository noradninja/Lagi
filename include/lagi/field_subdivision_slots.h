#pragma once
#include "field_placement_cache.h"
#include <algorithm>

namespace lagi {
// A permutation of the static prefix only. Never owns mapped storage.
// Keys select addresses. Exact physical tags still decide all payload reuse.
class FieldSubdivisionSlots {
    using Index=std::uint16_t;
    static constexpr Index empty=0xffff;
    static constexpr unsigned limit=65536/9, placements=512;
    struct Entry { FieldPlacementKey key; Index first; };
    Entry old[placements]{};
    Index slots[limit]{}, next[limit]{}, buckets[1024]{};
    bool used[limit]{};
    unsigned count=0, entries=0;
public:
    // Optional output indexed by current placement ordinal. A partial
    // reservation never certifies a range, even if holes later line up.
    struct Continuity {
        Index previous[placements]{};
        unsigned size=0;
        unsigned source(unsigned ordinal) const {
            return ordinal<size ? previous[ordinal] : empty;
        }
    };
    unsigned kept=0, shifted=0, common=0;
    unsigned size() const { return count; }
    unsigned physical(unsigned p) const { return p<count ? slots[p] : p; }
    void clear() { count=entries=kept=shifted=common=0; }

    // Each range ends at its actual emitted polygon cursor. Entries with
    // unknown keys participate in allocation but cannot reserve a slot.
    template<class Ranges>
    bool plan(const Ranges& ranges, std::size_t n, Continuity* proof=nullptr) {
        if (proof) proof->size=0;
        if (!n || n>limit || ranges.size()>placements || ranges.empty()) {
            clear();
            return false;
        }
        kept=shifted=common=0;
        std::fill_n(used,n,false);
        std::fill_n(next,n,empty);
        std::fill_n(buckets,1024,empty);
        const auto lookup=[&](const FieldPlacementKey& k) -> Index& {
            unsigned h=FieldPlacementHash{}(k)&1023;
            while (buckets[h]!=empty && !(old[buckets[h]].key==k))
                h=(h+1)&1023;
            return buckets[h];
        };
        for (unsigned i=0;i<entries;++i)
            if (old[i].key.generation) lookup(old[i].key)=Index(i);
        unsigned start=0, ordinal=0;
        for (const auto& r:ranges) {
            if (r.polygonEnd<=start || r.polygonEnd>n ||
                (r.key.generation && r.key.polygons!=r.polygonEnd-start)) {
                clear();
                return false;
            }
            if (proof) proof->previous[ordinal]=empty;
            if (r.key.generation && entries) {
                const auto match=lookup(r.key);
                if (match!=empty) {
                    const unsigned first=old[match].first;
                    const unsigned before=kept;
                    for (unsigned p=start;p<r.polygonEnd;++p) {
                        const auto s=slots[first+(p-start)];
                        if (s>=n || used[s]) continue;
                        used[s]=true;
                        next[p]=s;
                        ++kept;
                        shifted+=start!=first;
                    }
                    if (proof && kept-before==r.key.polygons)
                        proof->previous[ordinal]=Index(first);
                }
            }
            ++ordinal;
            start=unsigned(r.polygonEnd);
        }
        if (start!=n) { clear(); return false; }
        unsigned freeSlot=0;
        for (unsigned p=0;p<n;++p) {
            if (next[p]==empty) {
                // One unreserved address exists for every unmatched quad.
                while (used[freeSlot]) ++freeSlot;
                next[p]=Index(freeSlot++);
            }
            if (p==common && slots[p]==next[p] && p<count) ++common;
            slots[p]=next[p];
        }
        entries=start=0;
        for (const auto& r:ranges) {
            old[entries++]={r.key,Index(start)};
            start=unsigned(r.polygonEnd);
        }
        if (proof) proof->size=ordinal;
        count=unsigned(n);
        return true;
    }
};
} // namespace lagi
