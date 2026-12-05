#include "lagi/garil_boss_growth_timeline.h"
#include <cassert>
#include <fstream>
#include <iterator>
#include <vector>
#include <utility>
struct Hooks {
    lagi::BossGrowthTimeline& s;
    bool changeReady{},nextReady{},replaceReady{},allowCommit=true;
    unsigned begins{},prepares{},cameras{},replacements{},clears{},commits{},completeSounds{},restores{},ends{},releases{},exitTicks{};
    std::vector<int> pulseFrames,soundFrames,retentionFrames,flashFrames,followups;
    std::vector<std::pair<int,int>> morphs;
    explicit Hooks(lagi::BossGrowthTimeline& t):s(t){}
    bool beginChangeResource(){++begins;return true;}
    bool changeResourceReady(){return changeReady;}
    bool prepareNextDragon(){++prepares;return true;}
    bool nextDragonReady(){return nextReady;}
    bool beginCameraAndMorph(){++cameras;return true;}
    void morph(int w){assert(w>=0 && w<=0x10000);morphs.emplace_back(s.frame,w);}
    void requestFrameRetention(){retentionFrames.push_back(s.frame);}
    void triggerDragonEffect(){pulseFrames.push_back(s.frame);}
    void playPulseSound(){soundFrames.push_back(s.frame);}
    bool beginGrowthEffect(){flashFrames.push_back(s.frame);return true;}
    bool beginReplacement(){++replacements;return true;}
    bool replacementReady(){return replaceReady;}
    void clearDragonChangeFlag(){++clears;}
    bool commitDragon(unsigned level){assert(level==2&&clears==1);++commits;return allowCommit;}
    void playGrowthCompleteSound(){++completeSounds;}
    bool specialResultFollowup(){followups.push_back(s.frame);return true;}
    bool restoreCamera(){++restores;return true;}
    void advanceExitAngle(int delta){assert(delta==-0xb60b6);++exitTicks;}
    bool beginBattleEnd(){++ends;return true;}
    void releaseChangeResource(){assert(ends==1);++releases;}
};
int main(int argc,char** argv){
    assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<unsigned char> p((std::istreambuf_iterator<char>(f)),{});
    auto w=[&](unsigned a){auto i=a-0x06054000;return unsigned(p.at(i))*256+p.at(i+1);};
    auto l=[&](unsigned a){return w(a)*65536u+w(a+2);};
    assert(w(0x06060e3a)==0x1400 && l(0x06060e40)==0x060a96a8 && l(0x06060ef4)==0x0600b698);
    const unsigned entries[]={0x06060f42,0x06060f82,0x06060fbc,0x06060fde,0x06061018,0x06061048,0x0606108c,0x060610c4,0x060610d4,0x060610fe,0x06061120};
    for(unsigned i=0;i<11;++i)assert(0x06060f28+w(0x06060f2c+2*i)==entries[i]);
    assert(w(0x06060f66)==0x882b && w(0x06060f90)==0x882e && w(0x06060fac)==0x8830 && w(0x06060fcc)==0x8858);
    assert(w(0x06060fec)==0x885b && w(0x06061008)==0x885d && w(0x0606103e)==133);
    assert(w(0x06061152)==136 && w(0x06061156)==140 && w(0x0606115a)==180 && w(0x0606115c)==220);
    assert(l(0x06061174)==0x0600b956 && l(0x06061178)==0x0600b990 && l(0x0606117c)==0x06007280 && l(0x06061180)==0x0600ba00);
    assert(w(0x06061160)==340 && w(0x06061162)==346 && w(0x06061246)==0xe25a && l(0x06061300)==0xb60b6);
    assert(l(0x06060d70)==0x06035664 && l(0x06060d74)==0x10000 && l(0x06060d78)==0x0600b748);
    using namespace lagi;
    BossGrowthTimeline s;s.stagedLevel=2;Hooks h(s);auto tick=[&]{stepBossGrowthTimeline(s,h);};
    tick();assert(s.phase==1&&h.begins==1);for(int i=0;i<5;++i){tick();}assert(!h.prepares);
    h.changeReady=true;tick();assert(s.phase==2&&h.prepares==1);tick();assert(!h.cameras);
    h.nextReady=true;tick();assert(s.phase==3&&h.cameras==1&&s.frame==0);
    for(int i=0;i<220;++i){tick();}assert(s.subphase==7&&s.frame==220&&!s.fault);
    assert((h.pulseFrames==std::vector<int>{3,46,91,136}));assert((h.soundFrames==std::vector<int>{46,91,136}));
    assert((h.flashFrames==std::vector<int>{180}));assert(h.morphs.front()==std::make_pair(3,0x10000)&&h.morphs.back()==std::make_pair(220,0));
    assert(h.retentionFrames.size()==41+40+40+80);
    tick();assert(h.replacements==1&&s.subphase==8&&s.frame==221);
    for(int i=0;i<10;++i){tick();}assert(!h.clears&&!h.commits);
    h.replaceReady=true;tick();assert(h.clears==1&&s.subphase==9&&!h.commits);
    tick();assert(h.commits==1&&h.completeSounds==1&&s.subphase==10);
    while(s.phase==3){tick();}assert(s.phase==4&&s.frame==0&&h.restores==1&&(h.followups==std::vector<int>{340}));
    for(int i=0;i<91;++i){tick();}assert(!h.ends&&!s.finished);tick();assert(s.finished&&h.exitTicks==92&&h.ends==1&&h.releases==1);tick();assert(h.ends==1);
    BossGrowthTimeline late;late.phase=3;late.subphase=10;late.frame=340;Hooks lh(late);stepBossGrowthTimeline(late,lh);assert(late.fault&&!late.finished&&!lh.ends);
    BossGrowthTimeline failure;failure.phase=3;failure.subphase=9;failure.stagedLevel=2;Hooks fh(failure);fh.clears=1;fh.allowCommit=false;stepBossGrowthTimeline(failure,fh);assert(failure.fault&&!fh.completeSounds&&!fh.ends);
}
