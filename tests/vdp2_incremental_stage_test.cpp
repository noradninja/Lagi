#include "lagi/vdp2_dirty_audit.h"
#include <array>
#include <cassert>
#include <cstring>
using namespace lagi::vdp2_dirty;
struct StageModel {
    // Small payload per block; exercise the production policy, generation
    // helper, and mask semantics independently of GXM and task scheduling.
    using Payload=std::array<unsigned char,16>;
    std::array<Payload,blockCount> live{},shadow{};
    std::array<std::uint32_t,blockCount> generations{},banks[2]{};
    bool initialized=false;
    ScanPolicy policy{};
    Mask candidates{};
    unsigned bank=0;
    Observation stage(unsigned scope,std::uint32_t frame,bool verify){
        policy.noteFrame(frame);
        if(!initialized)candidates.all();
        const bool full=policy.begin(scope,initialized,verify||candidates.isAll());
        Observation audit{};
        for(unsigned b=0;b<blockCount;++b){
            if(shouldCompare(candidates,b,full)){
                const bool different=!initialized||live[b]!=shadow[b];
                audit.observe(candidates,b,different);
                if(different){shadow[b]=live[b];generations[b]=nextGeneration(generations[b]);}
            }
            banks[bank][b]=generations[b];
        }
        candidates.clear();initialized=true;
        if(scope&&audit.uncovered)policy.mismatch();
        bank^=1;
        return audit;
    }
    void write(unsigned b,unsigned byte,unsigned char value,bool tracked=true){
        live[b][byte]=value;if(tracked)candidates.set(b);
    }
};
int main(){
    StageModel fast{},reference{};
    for(unsigned frame=1;frame<=600;++frame){
        const unsigned scope=frame<300?1:2;
        if(frame%7==0){fast.policy.skipped();reference.policy.skipped();continue;}
        const unsigned b=(frame*17)%blockCount;
        const unsigned char value=static_cast<unsigned char>(frame);
        fast.write(b,frame%16,value);reference.write(b,frame%16,value);
        if(frame%11==0){ // mark and revert before staging
            fast.write(b,frame%16,0);reference.write(b,frame%16,0);
        }
        if(frame%23==0){fast.candidates.all();reference.candidates.all();}
        const auto fa=fast.stage(scope,frame,false);
        const auto ra=reference.stage(scope,frame,true);
        assert(fa.uncovered==0&&ra.uncovered==0);
        assert(fast.shadow==reference.shadow);
        assert(fast.generations==reference.generations);
        assert(fast.banks[fast.bank^1]==reference.banks[reference.bank^1]);
    }
    // Reference verification sees and repairs a deliberately missed CRAM
    // write before the pending generation bank is published.
    StageModel verified{};
    verified.stage(2,1,true);
    verified.write(128,2,41,false);
    auto miss=verified.stage(2,2,true);
    assert(miss.uncovered==1&&miss.misses.has(128)&&verified.policy.latched);
    assert(verified.shadow[128][2]==41&&verified.generations[128]==2);
    verified.write(5,1,42,false);
    assert(verified.stage(2,3,false).uncovered==1);
    // The experimental path cannot guarantee same-stage detection.
    // A missed change remains stale until the periodic full scan; verify
    // repair and permanent fallback rather than pretending it was safe.
    StageModel experimental{};
    experimental.stage(2,1,false);
    experimental.write(128,2,99,false);
    for(unsigned frame=2;frame<=120;++frame){
        assert(experimental.stage(2,frame,false).uncovered==0);
        assert(experimental.shadow[128][2]==0);
    }
    miss=experimental.stage(2,121,false);
    assert(miss.uncovered==1&&experimental.policy.latched);
    assert(experimental.shadow[128][2]==99&&experimental.generations[128]==2);
    experimental.write(7,0,3,false);
    assert(experimental.stage(2,122,false).uncovered==1);
    // Generation zero reserved after overflow; skipped-bank propagation.
    experimental.generations[7]=0xffffffffu;
    experimental.write(7,0,4);
    experimental.stage(2,123,false);
    assert(experimental.generations[7]==1&&experimental.banks[experimental.bank^1][7]==1);
}
