#include "lagi/native_vdp1_publication.h"
#include <cassert>
#include <cstdio>
int main() {
    using namespace lagi;
    int a=0,b=0;
    NativeVdp1OverlayEpoch scope;
    assert(!scope.epoch(&a));
    scope.enter(&a,true);auto epoch=scope.epoch(&a);assert(epoch && !scope.epoch(&b));
    scope.retire(&b);assert(scope.epoch(&a)==epoch);
    scope.retire(&a);assert(!scope.epoch(&a));
    scope.enter(&a,true);assert(scope.epoch(&a)>epoch);epoch=scope.epoch(&a);
    scope.enter(&b,false);assert(!scope.epoch(&a)&&!scope.epoch(&b));
    scope.enter(&b,true);assert(scope.epoch(&b)>epoch);epoch=scope.epoch(&b);
    scope.enter(nullptr,true);assert(!scope.epoch(nullptr)&&!scope.epoch(&b));
    scope.enter(&b,true);assert(scope.epoch(&b)>epoch);epoch=scope.epoch(&b);
    NativeVdp1OwnerRegistration registered;
    const auto ready=[](const void* owner){return *static_cast<const int*>(owner)!=0;};
    registered.enter(&a,ready);assert(!registered.readyEpoch());
    a=1;const auto first=registered.readyEpoch();assert(first);
    assert(!registered.retire(&b)&&registered.readyEpoch()==first);
    b=1;registered.enter(&b,ready);
    assert(registered.owner()==&b&&registered.readyEpoch()>first);
    assert(!registered.retire(&a));assert(registered.retire(&b));
    assert(!registered.readyEpoch());
    registered.enter(&a,nullptr);assert(!registered.owner()&&!registered.readyEpoch());
    registered.enter(&a,ready);assert(registered.readyEpoch()>first);
    registered.enter(nullptr,nullptr);assert(!registered.readyEpoch());
    NativeVdp1ControlMailbox mailbox;
    std::uint64_t publication=1;
    unsigned cases=0;
    for(unsigned a=0;a<256;++a)for(unsigned r=0;r<256;++r) {
        NativeVdp1Control source{epoch,std::uint8_t(a),std::uint8_t(r),publication};
        mailbox.stage(source);mailbox.discard();
        assert(!mailbox.publish(publication++).control.epoch);
        // Staging does not consume or mutate the producer's one-shot bytes.
        assert(source.epoch==epoch&&source.inhibitSwap==a&&source.retain==r);
        mailbox.stage(source);auto queued=mailbox.publish(publication++);
        assert(queued.publication==publication-1&&queued.control.epoch==epoch);
        assert(queued.control.inhibitSwap==a&&queued.control.retain==r&&queued.control.request==source.request);
        assert(!mailbox.publish(publication++).control.epoch);
        mailbox.stage({0,std::uint8_t(a),std::uint8_t(r),publication});
        auto inactive=mailbox.publish(publication++);
        assert(!inactive.control.epoch&&!inactive.control.inhibitSwap&&!inactive.control.retain&&!inactive.control.request);
        ++cases;
    }
    mailbox.stage({epoch,1,1});assert(!mailbox.publish(0).publication);
    assert(!mailbox.publish(publication++).control.epoch);
    std::printf("PASS %u frame-control byte combinations, rejected/repeated frames and overlay address reuse\n",cases);
}
