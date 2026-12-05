#include "lagi/garil_boss_growth_timeline.h"
#include <cassert>
#include <vector>
using namespace lagi;
enum Action { Pulse=1,Sound,Morph,Retention,Effect,Clear,Commit,Complete,Followup,Restore,Exit,End,Release };
struct Hooks {
    BossGrowthTimeline& s;
    Action fail;
    std::vector<Action> calls;
    void call(Action a){calls.push_back(a);if(a==fail)s.fault=true;}
    bool beginChangeResource(){return true;}
    bool changeResourceReady(){return true;}
    bool prepareNextDragon(){return true;}
    bool nextDragonReady(){return true;}
    bool beginCameraAndMorph(){return true;}
    void morph(int){call(Morph);}
    void requestFrameRetention(){call(Retention);}
    void triggerDragonEffect(){call(Pulse);}
    void playPulseSound(){call(Sound);}
    bool beginGrowthEffect(){call(Effect);return !s.fault;}
    bool beginReplacement(){return true;}
    bool replacementReady(){return true;}
    void clearDragonChangeFlag(){call(Clear);}
    bool commitDragon(unsigned){call(Commit);return !s.fault;}
    void playGrowthCompleteSound(){call(Complete);}
    bool specialResultFollowup(){call(Followup);return !s.fault;}
    bool restoreCamera(){call(Restore);return !s.fault;}
    void advanceExitAngle(int){call(Exit);}
    bool beginBattleEnd(){call(End);return !s.fault;}
    void releaseChangeResource(){call(Release);}
};
static void check(unsigned phase,unsigned sub,int frame,Action fail,std::vector<Action> expected){
    BossGrowthTimeline s;s.phase=phase;s.subphase=sub;s.frame=frame;s.followupDone=true;
    Hooks h{s,fail,{}};stepBossGrowthTimeline(s,h);
    assert(s.fault&&!s.finished&&h.calls==expected);
    for(int i=0;i<5;++i)stepBossGrowthTimeline(s,h);
    assert(h.calls==expected);
}
int main(){
    check(3,0,2,Pulse,{Pulse});
    check(3,1,45,Pulse,{Pulse});
    check(3,1,45,Sound,{Pulse,Sound});
    check(3,6,179,Morph,{Morph});
    check(3,6,179,Retention,{Morph,Retention});
    check(3,6,179,Effect,{Morph,Retention,Effect});
    check(3,8,222,Clear,{Clear});
    check(3,9,223,Commit,{Commit});
    check(3,9,223,Complete,{Commit,Complete});
    check(3,10,339,Followup,{Followup});
    check(3,10,345,Restore,{Restore});
    check(4,10,91,Exit,{Exit});
    check(4,10,91,End,{Exit,End});
    check(4,10,91,Release,{Exit,End,Release});
}
