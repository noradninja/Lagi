#pragma once
namespace lagi {
// Only after a successful transfer submission. Caller still owns the
// destination and must not bind it until completion succeeds.
template<class Work, class Finish>
inline bool retire_native_clear(bool overlap, Work work, Finish finish) {
    if(overlap)work();
    return finish()>=0;
}
inline bool clear_trial_overlap(unsigned long long publication) {
    const auto phase=(publication/30u)%4u;
    return phase==1 || phase==2;
}
}
