#pragma once
#include "field_subdivision_slots.h"
#include "neptune/subdivision_topology.h"
#include <cstring>

namespace lagi {
// Snapshot only CPU metadata before assembly resizes the logical prefix.
// The caller must prove immutable model generation and storage continuity.
struct FieldPlacementPrep {
    FieldSubdivisionSlots::Continuity continuity;
    std::uint16_t materials[neptune::kSubdivisionMaxQuads]{};
    std::uint8_t valid[neptune::kSubdivisionMaxQuads]{};
    unsigned count=0;
    void reset() { count=continuity.size=0; }
    void capture(unsigned n, const std::uint16_t* bindings, const std::uint8_t* bits) {
        reset();
        if (!n || n>neptune::kSubdivisionMaxQuads || !bindings || !bits) return;
        std::memcpy(materials,bindings,n*sizeof(*bindings));
        std::memcpy(valid,bits,n);
        count=n;
    }
    bool matches(unsigned ordinal,const std::uint16_t* bindings,unsigned length) const {
        const unsigned first=continuity.source(ordinal);
        return bindings && length && first<count && length<=count-first &&
            !std::memcmp(materials+first,bindings,length*sizeof(*bindings));
    }
    // Keep zero bits for unseen quads. They need XYZ on first reveal.
    void transfer(unsigned ordinal,std::uint8_t* dst,unsigned length) const {
        const unsigned first=continuity.source(ordinal);
        if (dst && first<count && length<=count-first)
            std::memcpy(dst,valid+first,length);
    }
};
} // namespace lagi
