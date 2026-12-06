#include "lagi/e021_teardown.h"
#include <initializer_list>
#include <cassert>
using namespace lagi;
using P=E021AudioPhase;using R=E021TeardownResult;using T=E021TeardownPhase;
struct Services{
    bool closeReady=true,stopReady=true,unlinked=false,worker=true,queue=true,release=true,retire=true;
    bool completed=false;P audio=P::Ramping;
    unsigned closed{},stopped{},queued{},released{},retired{};
    bool closeStream(){if(!closeReady)return false;++closed;return true;}
    bool stopChildren(){assert(closed==1);if(!stopReady)return false;++stopped;return true;}
    bool childrenUnlinked(){assert(stopped==1);return unlinked;}
    P audioPhase(){assert(unlinked);return audio;}
    bool workerAvailable(){return worker;}
    bool queueRetire(bool success){assert(unlinked&&audio!=P::Retiring);if(!queue)return false;++queued;completed=success;audio=P::Retiring;return true;}
    bool releaseResources(){assert(unlinked&&closed==1&&stopped==1);if(!release)return false;++released;return true;}
    bool retireReceipt(){assert(released==1);if(!retire)return false;++retired;return true;}
};
int main(){
    for(unsigned i=0;i<100;++i){
        E021Teardown t;Services s;assert(t.tick(s)==R::Blocked&&t.begin(true,true,true)&&!t.begin(true,true,true));
        s.closeReady=false;assert(t.tick(s)==R::Blocked&&!s.closed);s.closeReady=true;
        assert(t.tick(s)==R::Waiting&&s.closed==1);s.stopReady=false;assert(t.tick(s)==R::Blocked&&!s.stopped);s.stopReady=true;
        assert(t.tick(s)==R::Waiting&&s.stopped==1);
        for(unsigned j=0;j<20;++j)assert(t.tick(s)==R::Waiting&&!s.released&&!s.queued);
        s.unlinked=true;assert(t.tick(s)==R::Waiting&&t.phase()==T::Audio);
        for(unsigned j=0;j<20;++j)assert(t.tick(s)==R::Waiting&&!s.queued);
        s.audio=P::Ramped;s.queue=false;assert(t.tick(s)==R::Waiting&&!s.queued);s.queue=true;
        assert(t.tick(s)==R::Waiting&&s.queued==1&&s.completed);
        for(unsigned j=0;j<20;++j)assert(t.tick(s)==R::Waiting&&!s.released&&s.queued==1);
        s.audio=P::Retired;assert(t.tick(s)==R::Waiting&&t.phase()==T::Resources);
        s.release=false;assert(t.tick(s)==R::Blocked&&!s.released);s.release=true;
        assert(t.tick(s)==R::Waiting&&s.released==1);s.retire=false;assert(t.tick(s)==R::Blocked&&!s.retired);s.retire=true;
        assert(t.tick(s)==R::Succeeded&&s.retired==1&&t.tick(s)==R::Succeeded&&s.released==1);
    }
    for(auto audio:{P::Ready,P::Started,P::Ramped,P::Failed}){
        E021Teardown t;Services s;s.unlinked=true;s.audio=audio;
        assert(t.begin(false,true,true));for(unsigned j=0;j<4;++j)assert(t.tick(s)==R::Waiting);
        assert(s.queued==1&&!s.completed);s.audio=P::Retired;assert(t.tick(s)==R::Waiting&&t.tick(s)==R::Waiting&&t.tick(s)==R::Failed);
    }
    // Audio admission never occurred, even though partial entry owns resources.
    {E021Teardown t;Services s;s.unlinked=true;s.worker=false;assert(t.begin(false,false,false));for(unsigned j=0;j<5;++j)assert(t.tick(s)==R::Waiting);assert(t.tick(s)==R::Failed&&!s.queued);}
    // Late failure after accepted script cannot advance; a lost worker cannot
    // fabricate a retirement acknowledgement even with a completed ramp.
    {E021Teardown t;Services s;s.unlinked=true;s.audio=P::Ramped;assert(t.begin(true,true,true));for(unsigned j=0;j<3;++j)t.tick(s);s.worker=false;assert(t.tick(s)==R::Blocked&&!s.queued&&!s.released);s.worker=true;assert(t.tick(s)==R::Waiting&&!s.completed);s.audio=P::Retired;t.tick(s);t.tick(s);assert(t.tick(s)==R::Failed);}
    {E021Teardown t;Services s;s.unlinked=true;s.audio=P::Retired;assert(t.begin(true,true,true));for(unsigned j=0;j<3;++j)t.tick(s);assert(t.tick(s)==R::Blocked&&!s.released);}
    {E021Teardown t;Services s;s.unlinked=true;s.audio=P::Failed;assert(t.begin(true,true,true));for(unsigned j=0;j<4;++j)t.tick(s);assert(!s.completed);s.audio=P::Retired;t.tick(s);t.tick(s);assert(t.tick(s)==R::Failed);}
}
