"""Exercise generated raw-PCM retirement using the production source anchors.
Usage: python tests/native_town_voice_host_test.py /path/to/AzelLib
The disc, scheduler and audio queue APIs are host mocks; not a Vita build.
"""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[1]
source = Path(sys.argv[1]) / 'town/townCutscene.cpp'

def extract(text, signature):
    start = text.index(signature + '\n{')
    return text[start:text.index('\n}', start) + 2]

raw = extract((repo / 'CMakeLists.txt').read_text(),
              'static void lagiUpdateRawTownPCM(sStreamingFile* stream)')
with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    (root / 'input.cpp').write_text(source.read_text() + '\n' + raw + '\n')
    (root / 'generate.cmake').write_text('include("${ADAPTER}")\nfile(READ "${INPUT}" text)\n'
        'lagi_adapt_native_town_voice("${text}" text)\nfile(WRITE "${OUTPUT}" "${text}")\n')
    subprocess.run(['cmake', '-DADAPTER=' + str(repo/'cmake/native_town_voice.cmake'),
        '-DINPUT=' + str(root/'input.cpp'), '-DOUTPUT=' + str(root/'generated.cpp'),
        '-P', str(root/'generate.cmake')], check=True)
    text = (root/'generated.cpp').read_text()
    stop = extract(text, 'void stopPCMStreaming(sStreamingFile* pStreamingFile)')
    # Retain the new guards, mock the existing EPK-only remainders.
    stop = stop[:stop.index('    sPCMStreamMetadata* pMetadata')] + '    ++epkStops;\n}\n'
    draw = extract(text, 'void sCutsceneTask::Draw(sCutsceneTask* pThis)')
    draw = draw[:draw.index('\n    if ((g_fadeControls')] + '\n    ++epkDraws;\n}\n'
    pre = r'''
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
using s32=int32_t; using u32=uint32_t; using u64=uint64_t; using u8=uint8_t;
struct sPCMStreamMetadata{u32 m10_totalFrames;};
struct GfsHn{void* fHandle{};};
struct sStreamingFile{
    sPCMStreamMetadata* m194{}; u8* m18_audioBuffer{};
    struct {GfsHn m0_gfsHandle; u32 m8_readIsPending{},m18_fileSize{};}m198;
    struct {s32 m0=2; u32 m50{},m84_frameIndex{},m24_currentPositionInFile{},m28{},m60=22050;
        u8 *m34_pBufferRead{},*m38{},*m3C{};}m28;
};
struct Task {bool finished{};void markFinished(){finished=true;}};
struct sCutsceneTask {sStreamingFile* m0{};u8* m1D4{};Task task{};Task* getTask(){return &task;}
    static void Delete(sCutsceneTask*);static void Draw(sCutsceneTask*);static void cutsceneDrawSub0(sCutsceneTask*,s32);};
sCutsceneTask* gCutsceneTask{};
unsigned closeCalls{},queueStops{},frees{},epkStops{},queued{},submitCalls{},epkDraws{},inputs{},startCalls{},createCalls{};
struct {s32 mF0{},mF4{};}npcData0;
void* twnMainLogicTask{};sCutsceneTask fresh;
template<class T>T* createSubTaskWithArg(void*,s32){++createCalls;return &fresh;}
void scriptFunction_60573d8Sub0(sStreamingFile*){++startCalls;}
s32 scriptFunction_605861eSub0Sub0(sStreamingFile* s){return s?s->m28.m0:-1;}
bool lagiIsRawTownPCM(const sStreamingFile* s){return s&&s->m194==reinterpret_cast<sPCMStreamMetadata*>(s->m18_audioBuffer);}
void sCutsceneTask::cutsceneDrawSub0(sCutsceneTask*,s32 speed){assert(speed==4);++inputs;}
int submitResult{};bool readFailure{};sStreamingFile* queueOwner{};
void GFS_Close(GfsHn h){assert(h.fHandle);++closeCalls;}
void lagiStopCutscenePCM(sStreamingFile* s){if(queueOwner==s){++queueStops;queueOwner=nullptr;queued=0;}}
void dramFree(u8* p){assert(p);++frees;}
void stopPCMStreaming(sStreamingFile*);
void updateStreamingFileRead(sStreamingFile* s){if(readFailure)stopPCMStreaming(s);}
int lagiSubmitCutscenePCM(sStreamingFile* s,const u8*,u32 bytes,u32,int,int,const u8*,size_t){
    ++submitCalls;if(submitResult==0){queueOwner=s;queued+=bytes/2;}return submitResult;
}
void executeCutsceneCommandsSub0Sub0(sStreamingFile* s,int n){s->m28.m28+=n;}
unsigned lagiCutscenePCMQueued(sStreamingFile* s){return s==queueOwner?queued:0;}
namespace lagi::platform::logging{template<class... T>void writef(T...) {}}
'''
    post = r'''
int main(){
    sPCMStreamMetadata meta{60}; u8 buffer[8]{};
    sStreamingFile s; s.m194=&meta; s.m18_audioBuffer=reinterpret_cast<u8*>(&meta);
    s.m198.m0_gfsHandle.fHandle=&s;s.m198.m18_fileSize=8;
    s.m28.m24_currentPositionInFile=8;s.m28.m34_pBufferRead=buffer;s.m28.m38=buffer+8;s.m28.m3C=buffer;
    submitResult=-1;lagiUpdateRawTownPCM(&s);assert(s.m28.m28==0&&closeCalls==0);
    submitResult=0;lagiUpdateRawTownPCM(&s);assert(s.m28.m28==8&&queued==4&&s.m28.m0==3&&closeCalls==0);
    lagiUpdateRawTownPCM(&s);assert(closeCalls==0&&s.m28.m84_frameIndex==0);
    queued=0;lagiUpdateRawTownPCM(&s);assert(s.m28.m0==5&&s.m28.m84_frameIndex==60&&closeCalls==1&&queueStops==1);
    stopPCMStreaming(&s);assert(closeCalls==1&&queueStops==1&&epkStops==0);
    sStreamingFile fail;fail.m28.m0=-1;stopPCMStreaming(&fail);assert(fail.m28.m0==5&&epkStops==0);
    sStreamingFile readError=s;readError.m28.m0=3;readError.m28.m28=0;readError.m198.m0_gfsHandle.fHandle=&readError;
    readFailure=true;auto calls=submitCalls;lagiUpdateRawTownPCM(&readError);readFailure=false;
    assert(submitCalls==calls&&readError.m28.m0==5&&closeCalls==2);
    sCutsceneTask old{&s,buffer}, successor;gCutsceneTask=&successor;
    sCutsceneTask::Delete(&old);sCutsceneTask::Delete(&old);
    assert(frees==1&&closeCalls==2&&gCutsceneTask==&successor);
    sStreamingFile epk;epk.m194=&meta;stopPCMStreaming(&epk);assert(epkStops==1);
    sCutsceneTask retired{&s,buffer};sCutsceneTask::Draw(&retired);
    assert(retired.task.finished&&inputs==0&&epkDraws==0);
    sCutsceneTask voice{&s,buffer};gCutsceneTask=&voice;sCutsceneTask::Draw(&voice);
    assert(voice.task.finished&&inputs==1&&epkDraws==0);
    sCutsceneTask normal{&epk,buffer};sCutsceneTask::Draw(&normal);assert(epkDraws==1);
    npcData0.mF0=1;npcData0.mF4=0;townCreateCutscene(1);
    assert(!gCutsceneTask&&npcData0.mF0==1&&npcData0.mF4==0&&createCalls==0);
    npcData0.mF0=0;townCreateCutscene(1);
    assert(gCutsceneTask==&fresh&&npcData0.mF0==0&&npcData0.mF4==0&&createCalls==1&&startCalls==1);
    puts("PASS raw PCM queue drain, busy retry, read failure, close, voice draw and VM flag ownership");
}
'''
    body = '\n'.join([extract(text, 'static void lagiCloseRawPCM(sStreamingFile* stream)'), stop,
                     extract(text, 'static void lagiUpdateRawTownPCM(sStreamingFile* stream)'),
                     extract(text, 'void sCutsceneTask::Delete(sCutsceneTask* pThis)'), draw,
                     extract(text, 's32 townCreateCutscene(s32 arg)')])
    (root/'test.cpp').write_text(pre+body+post)
    subprocess.run([os.environ.get('CXX','g++'), '-std=c++20','-Wall','-Wextra','-Werror',
        '-fsanitize=address,undefined','-no-pie',str(root/'test.cpp'),'-o',str(root/'test')],check=True)
    subprocess.run([str(root/'test')],check=True)
