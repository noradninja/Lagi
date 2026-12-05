#pragma once

namespace lagi {
// A finish flag is also used by external cancellation and overlay teardown.
// Only the authored emitter's terminal update may publish completion.
struct BossGrowthEffectLifetime {
    enum class State { NotStarted, Running, Completed, Retired, Fault };
    State state{State::NotStarted};
    bool start() {
        if(state!=State::NotStarted)return false;
        state=State::Running;return true;
    }
    bool complete() {
        if(state!=State::Running)return false;
        state=State::Completed;return true;
    }
    // Linked includes the scheduler's first (Delete callback) pass.
    bool observe(bool linked,bool finished) {
        if(state==State::Running && (!linked || finished))state=State::Fault;
        if(state==State::Completed && !linked)state=State::Retired;
        return state!=State::Fault;
    }
    bool replacementAllowed()const{return state==State::Retired;}
};
}
