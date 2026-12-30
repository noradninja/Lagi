#pragma once
#include <array>
#include <cstddef>
#include <limits>
#include <string_view>

namespace lagi {
// Diagnostic-only bounded deduplication. A change in the native mode,
// submode, or quadrant opens a new observation epoch.
struct RadarAuditContext {
    int mode, submode, quadrant;
    constexpr bool operator==(const RadarAuditContext& rhs) const {
        return mode == rhs.mode && submode == rhs.submode && quadrant == rhs.quadrant;
    }
};
struct RadarAuditSignature {
    std::string_view event;
    unsigned before, after, request;
    int priorQuadrant;
    constexpr bool operator==(const RadarAuditSignature& rhs) const {
        return event == rhs.event && before == rhs.before && after == rhs.after
            && request == rhs.request && priorQuadrant == rhs.priorQuadrant;
    }
};
struct RadarAuditDecision { bool emit; unsigned priorSuppressed; };
class NativeRadarAuditFilter {
    std::array<RadarAuditSignature,32> seen_{};
    RadarAuditContext context_{-1,-1,-1};
    std::size_t count_=0;
    unsigned suppressed_=0;
public:
    void reset() { *this = {}; }
    RadarAuditDecision observe(RadarAuditContext context, RadarAuditSignature signature) {
        unsigned prior=0;
        if (!(context_ == context)) {
            prior=suppressed_;
            context_=context;
            count_=0;
            suppressed_=0;
        }
        for (std::size_t i=0; i<count_; ++i) {
            if (seen_[i] == signature) {
                suppress();
                return {false,prior};
            }
        }
        if (count_ == seen_.size()) {
            suppress();
            return {false,prior};
        }
        seen_[count_++]=signature;
        return {true,prior};
    }
private:
    void suppress() {
        if (suppressed_ < std::numeric_limits<unsigned>::max()) ++suppressed_;
    }
};
}
