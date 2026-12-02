#pragma once
#include <cstdint>
#include <utility>
#include <vector>

namespace lagi {
// 0600B5A8 / 0600B698 / 0600B956 / 0600B990. The file level wraps
// at eight; the result's staged stats level is independently capped.
constexpr unsigned bossGrowthNextFileLevel(unsigned current) {
    return current<7?current+1:0;
}
struct BossGrowthFilePair { const char* mcb{};const char* cgb{}; };
struct BossGrowthFilePlan {
    unsigned currentLevel{},nextFileLevel{};
    BossGrowthFilePair current{},transition{},replacement{};
};
struct BossGrowthResourcePair {
    std::vector<std::uint8_t> mcb,cgb;
};
// All three pairs are independently owned. No active model bundle,
// canonical VRAM destination, or global dragon state is changed here.
// The host prefetches the replacement pair in its own storage rather
// than directing the original asynchronous loader at canonical addresses.
class BossGrowthResources {
public:
    enum class Stage { Empty,Prepared,SourceLatched,SourceReady,ReplacementRequested,ReplacementLatched,ReplacementReady };
    Stage stage() const {return stage_;}
    unsigned currentLevel() const {return currentLevel_;}
    unsigned nextFileLevel() const {return nextFileLevel_;}
    const BossGrowthResourcePair& current() const {return current_;}
    const BossGrowthResourcePair& transition() const {return transition_;}
    const BossGrowthResourcePair& replacement() const {return replacement_;}
    template<class Reader>
    bool prepare(const BossGrowthFilePlan& plan,Reader read) {
        if(stage_!=Stage::Empty || plan.currentLevel>8 ||
            plan.nextFileLevel!=bossGrowthNextFileLevel(plan.currentLevel) ||
            !plan.current.mcb || !plan.current.cgb || !plan.replacement.mcb || !plan.replacement.cgb ||
            bool(plan.transition.mcb)!=bool(plan.transition.cgb))return false;
        // Read into local owners; even a failure after the fifth file
        // cannot publish partial data or alter a live dragon.
        BossGrowthResourcePair source,change,next;
        if(!readPair(plan.current,source,read))return false;
        if(plan.transition.mcb && !readPair(plan.transition,change,read))return false;
        if(!readPair(plan.replacement,next,read))return false;
        current_=std::move(source);transition_=std::move(change);replacement_=std::move(next);
        currentLevel_=plan.currentLevel;nextFileLevel_=plan.nextFileLevel;
        stage_=Stage::Prepared;return true;
    }
    bool sourceReady() {
        // Saturn latches the successful first poll and still returns false.
        if(stage_==Stage::Prepared){stage_=Stage::SourceLatched;return false;}
        if(stage_==Stage::SourceLatched)stage_=Stage::SourceReady;
        return stage_==Stage::SourceReady;
    }
    bool beginReplacement() {
        if(stage_!=Stage::SourceReady)return false;
        stage_=Stage::ReplacementRequested;return true;
    }
    bool replacementReady() {
        if(stage_==Stage::ReplacementRequested){stage_=Stage::ReplacementLatched;return false;}
        if(stage_==Stage::ReplacementLatched)stage_=Stage::ReplacementReady;
        return stage_==Stage::ReplacementReady;
    }
    void reset() {*this=BossGrowthResources{};}
private:
    template<class Reader>
    static bool readPair(const BossGrowthFilePair& names,BossGrowthResourcePair& out,Reader& read) {
        return read(names.mcb,out.mcb) && out.mcb.size()>=12 &&
            read(names.cgb,out.cgb) && !out.cgb.empty();
    }
    Stage stage_=Stage::Empty;
    unsigned currentLevel_{},nextFileLevel_{};
    BossGrowthResourcePair current_,transition_,replacement_;
};
// Native adapter uses Azel's dragonFilenameTable and mounted-disc reader.
bool prepareNativeBossGrowthResources(BossGrowthResources& out,unsigned currentLevel);
}
