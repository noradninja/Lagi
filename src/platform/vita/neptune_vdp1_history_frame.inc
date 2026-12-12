// Renderer-thread history transaction. Normal presentation still resolves the
// newly drawn image immediately, as it did before the history service. Only
// explicit retain-with-swap requests are supported here; physical +4 holds
// require a separate display scheduling decision and are NOT inferred from
// the observed (unconsumed) Azel bytes.
static lagi::NativeVdp1RenderHistory g_vdp1RenderHistory;
static NeptuneVdp1ColorBank g_vdp1ReplayScratch;
static NeptuneVdp1ColorBank* g_spriteLayerBank=&g_vdp1ColorBanks[0];
static std::uint64_t g_vdp1HistoryUnavailableEpoch=0;

static void releaseVdp1HistoryFrameResources() {
    g_vdp1RenderHistory.reset();g_vdp1HistoryUnavailableEpoch=0;
    g_spriteLayerBank=&g_vdp1ColorBanks[0];
    releaseVdp1ColorBank(g_vdp1ReplayScratch);
}
class NeptuneVdp1FrameScope {
public:
    NeptuneVdp1FrameScope() {g_spriteLayerBank=&g_vdp1ColorBanks[0];}
    ~NeptuneVdp1FrameScope() {
        if(pending_)g_vdp1RenderHistory.finish(ticket_,false);
        if(!accepted_)g_vdp1RenderHistory.reset();
        g_spriteLayerBank=&g_vdp1ColorBanks[0];
    }
    NeptuneVdp1FrameScope(const NeptuneVdp1FrameScope&)=delete;
    NeptuneVdp1FrameScope& operator=(const NeptuneVdp1FrameScope&)=delete;
    bool begin(const lagi::NativeVdp1PublishedControl& state,unsigned layout,bool retain,bool allowDirect=false) {
        if(pending_ || accepted_ || !state.control.epoch ||
           g_vdp1HistoryUnavailableEpoch==state.control.epoch)return false;
        if(!g_vdp1RenderHistory.begin(state.control.epoch,state.publication,layout,
            0,retain?1:0,ticket_))return false;
        pending_=true;
        auto* bank=ensureVdp1ColorBank(ticket_.roles.draw);
        direct_=ticket_.color.preserve && allowDirect;
        if(!bank || (ticket_.color.preserve && !direct_ &&
           (!ensureVdp1ColorStorage(g_vdp1ReplayScratch,2) || !prepareVdp1Replay()))) {
            g_vdp1HistoryUnavailableEpoch=state.control.epoch;
            cancel();return false;
        }
        if(ticket_.color.preserve && !direct_) {
            source_=bank;g_spriteLayerBank=&g_vdp1ReplayScratch;
        } else g_spriteLayerBank=bank;
        return true;
    }
    // Call only after successfully opening the world scene. In-place
    // retention needs no copy; record that its world scene actually began.
    bool replay() {
        if(direct_) {
            if(!pending_ || directStarted_)return false;
            directStarted_=true;return true;
        }
        if(!source_)return true;
        if(replayAttempted_)return false;
        replayAttempted_=true;
        replayed_=drawVdp1Replay(*source_,*g_spriteLayerBank);
        return replayed_;
    }
    bool replayed() const {return replayed_;}
    bool preservesInPlace() const {return pending_ && direct_;}
    bool directRetained() const {return accepted_ && direct_ && directStarted_;}
    bool retained() const {return accepted_ && (replayed_ || (direct_ && directStarted_));}
    bool willReplay() const {return pending_ && source_ && !replayAttempted_;}
    void cancel() {
        if(pending_)g_vdp1RenderHistory.finish(ticket_,false);
        pending_=false;source_=nullptr;replayAttempted_=replayed_=false;
        direct_=directStarted_=false;
        g_vdp1RenderHistory.reset();g_spriteLayerBank=&g_vdp1ColorBanks[0];
    }
    // Called only after world/final scene stores, GPU retirement and accepted
    // display submission. Replay exchanges retired descriptors; direct
    // retention keeps its bank in place. Aborted writes invalidate history
    // in cancel/destructor, so they can never be re-used as valid history.
    bool accept() {
        if(!pending_)return false;
        if((source_ && !replayed_) || (direct_ && !directStarted_)) {cancel();return false;}
        accepted_=g_vdp1RenderHistory.finish(ticket_,true);
        const bool retained=accepted_ && (source_ || direct_);
        if(accepted_ && source_)std::swap(*source_,g_vdp1ReplayScratch);
        pending_=false;source_=nullptr;
        return retained;
    }
private:
    lagi::NativeVdp1RenderHistory::Ticket ticket_{};
    NeptuneVdp1ColorBank* source_{};
    bool pending_{},accepted_{},replayAttempted_{},replayed_{},direct_{},directStarted_{};
};
