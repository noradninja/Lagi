#include "lagi/e021_audio_exit.h"
#include "lagi/native_e021_audio.h"
#include "lagi/native_e022_audio.h"
#include "lagi/lagi_azel_upstream_prelude.h"
#include "lagi/platform.h"
#include "lagi/audio_diagnostics.h"
#include "lagi/disc_image.h"
#include "audio/soundDriver.h"
#include "lagi_dsp_platform.h"
#include "audio/soundDataTable.h"
#include "common.h"
#include "commonOverlay.h"
#include "kernel/fileBundle.h"
#include "lagi/native_audio_stack.h"
#include "lagi/native_audio_banks.h"
#include "lagi/native_morph_sound.h"
#include "lagi/native_morph_audio.h"
#include "lagi/streamed_pcm.h"
#include "lagi/cutscene_audio.h"
#include "lagi/audio_output_owner.h"
#include "lagi/cdda_stream.h"
#include "lagi/title_cdda.h"
#ifndef LAGI_BATTLE_AUDIO_STACK
#define LAGI_BATTLE_AUDIO_STACK 0
#endif

#include <array>
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <vector>

#include <psp2/kernel/cpu.h>
#include <psp2/kernel/threadmgr.h>

extern "C" {
#include "ao.h"
#include "eng_ssf/m68k.h"
#include "eng_ssf/scsp.h"
#include "eng_ssf/sat_hw.h"

extern volatile unsigned lagi_dsp_mix_serial;
extern volatile unsigned lagi_dsp_fast_path;
extern volatile unsigned lagi_dsp_selected_backend;
extern volatile unsigned lagi_dsp_selected_hash;
extern volatile unsigned lagi_dsp_mix_steps;
extern volatile unsigned lagi_dsp_mix_iwt;
extern volatile unsigned lagi_dsp_mix_twt;
extern volatile unsigned lagi_dsp_mix_mrd;
extern volatile unsigned lagi_dsp_mix_mwt;
extern volatile unsigned lagi_dsp_mix_ewt;
extern volatile unsigned lagi_dsp_mix_adrl;
extern volatile unsigned lagi_dsp_mix_frcl;
extern volatile unsigned lagi_dsp_mix_yrl;
extern volatile unsigned lagi_dsp_mix_xinput;
extern volatile unsigned lagi_dsp_mix_yfrc;
extern volatile unsigned lagi_dsp_mix_ycoef;
extern volatile unsigned lagi_dsp_mix_yreg;
extern volatile unsigned lagi_dsp_mix_satshift;
extern volatile unsigned lagi_dsp_mix_wrapshift;
extern volatile unsigned lagi_dsp_mix_unpack;
extern volatile unsigned lagi_dsp_mix_pack;
extern volatile unsigned lagi_dsp_mix_noflr;
extern volatile unsigned lagi_dsp_mix_noflw;
extern volatile unsigned lagi_dsp_profile_sample;
extern volatile unsigned long long lagi_dsp_profile_last_us;
extern volatile unsigned lagi_dsp_profile_backend_last;
}

namespace {

constexpr unsigned kScspRate = 44100;
constexpr unsigned kTargetQueuedFrames = 2048;
constexpr unsigned kRenderChunkFrames = 256;
constexpr int kM68kCyclesPerSample = (11300000 / 60) / 735;

struct ScspSlotProfile {
    std::uint64_t active = 0;
    std::uint64_t pcm8 = 0;
    std::uint64_t pcm16 = 0;
    std::uint64_t nonPcm = 0;
    std::uint64_t plfo = 0;
    std::uint64_t alfo = 0;
    std::uint64_t modulation = 0;
    std::uint64_t ringWrites = 0;
    std::uint64_t dspSends = 0;
    std::uint64_t directSends = 0;
    std::uint64_t effectReturns = 0;
    unsigned activeMax = 0;
    unsigned samples = 0;
};

void sample_scsp_slot_profile(ScspSlotProfile& profile)
{
    unsigned active = 0;
    unsigned pcm8 = 0;
    unsigned pcm16 = 0;
    unsigned nonPcm = 0;
    unsigned plfo = 0;
    unsigned alfo = 0;
    unsigned modulation = 0;
    unsigned ringWrites = 0;
    unsigned dspSends = 0;
    unsigned directSends = 0;
    unsigned effectReturns = 0;

    for (unsigned i = 0; i < 32; ++i) {
        struct _SLOT* slot = &SCSP.Slots[i];
        if (!slot->active)
            continue;

        ++active;
        if (SSCTL(slot) != 0)
            ++nonPcm;
        else if (PCM8B(slot) != 0)
            ++pcm8;
        else
            ++pcm16;

        if (PLFOS(slot) != 0)
            ++plfo;
        if (ALFOS(slot) != 0)
            ++alfo;
        if (MDL(slot) != 0 || MDXSL(slot) != 0 || MDYSL(slot) != 0)
            ++modulation;
        if (!STWINH(slot))
            ++ringWrites;
        if (IMXL(slot) != 0)
            ++dspSends;
        if (DISDL(slot) != 0)
            ++directSends;
    }

    for (unsigned i = 0; i < 16; ++i) {
        struct _SLOT* slot = &SCSP.Slots[i];
        if (EFSDL(slot) != 0)
            ++effectReturns;
    }

    profile.active += active;
    profile.pcm8 += pcm8;
    profile.pcm16 += pcm16;
    profile.nonPcm += nonPcm;
    profile.plfo += plfo;
    profile.alfo += alfo;
    profile.modulation += modulation;
    profile.ringWrites += ringWrites;
    profile.dspSends += dspSends;
    profile.directSends += directSends;
    profile.effectReturns += effectReturns;
    profile.activeMax = std::max(profile.activeMax, active);
    ++profile.samples;
}

unsigned sampled_average(std::uint64_t total, unsigned samples)
{
    return samples != 0
        ? static_cast<unsigned>((total + (samples / 2)) / samples)
        : 0;
}

struct ScspCommand {
    s8 bytes[16]{};
};

struct PendingSound {
    s32 soundIndex = -1;
    s32 bankIndex = 0;
    s32 volume = 0x7f;
    s32 arg = 0;
};

struct ActiveSound {
    s16 soundIndex = -1;
    s16 volume = 0x80;
    bool stopped = false; // retain physical routing until transfer/stop acknowledgement
};

enum class AudioEventType : std::uint8_t {
    LoadBanks,
    StopBanks,
    Sound,
    FadeAll,
    BattleMark,
    PopSequence,
    CddaPlay,
    CddaStop,
    E021ExitRamp,
    E021Prepare,
    E021StartSound,
    E021Retire,
    E022Prepare,
    E022Start,
    E022Retire,
    MorphBegin, MorphTrigger, MorphUpdate, MorphRelease, MorphRestore
};

struct AudioEvent {
    AudioEventType type = AudioEventType::Sound;
    s32 a = 0;
    s32 b = 0;
    s32 c = 0;
    s32 d = 0;
    std::uint32_t generation = 0; // native cinematic events only
};

constexpr unsigned kAudioEventCapacity = 256;
constexpr unsigned kAudioEventMask = kAudioEventCapacity - 1;

std::atomic<unsigned long long> g_audioTraceSerial{0};
bool g_scspInitialized = false;
const sSequenceConfig* g_sequence = nullptr;
lagi::StreamedPCM<> g_cutscenePCM;
lagi::CddaStream g_cdda;
const void* g_cutscenePCMOwner=nullptr; // parser-thread owned
unsigned g_cutscenePCMPackets=0;
s32 g_sequenceNumber = -1;
s32 g_loadingState = -1;
s32 g_maxDistance = 0x200000;
s16 g_baseVolume = 100;
std::array<ActiveSound, 8> g_activeSounds{};
lagi::NativeAudioStack<std::array<ActiveSound,8>> g_sequenceStack;
std::array<ActiveSound,8> g_resumeSounds{};
bool g_resumeAfterLoad=false;
lagi::NativeAudioBankResidency g_bankResidency;
const sSequenceConfig* g_previousSequence=nullptr;
std::array<ActiveSound,8> g_transitionSounds{};
u8 g_stoppedBankMask=0;
u8 g_stoppedSlotMask=0;
std::vector<ScspCommand> g_commands;
std::vector<PendingSound> g_pendingSounds;
std::array<std::int16_t, kRenderChunkFrames * 2> g_mixBuffer{};
std::array<AudioEvent, kAudioEventCapacity> g_audioEvents{};
std::atomic<unsigned> g_audioEventWrite{0};
std::atomic<unsigned> g_audioEventRead{0};
std::atomic<std::uint32_t> g_morphCancelledThrough{0},g_morphAcquiredOwner{0};
bool g_morphPlayerReady=false; // worker-owned, established by successful bank load
std::atomic<bool> g_audioWorkerStop{false};
std::atomic<bool> g_audioWorkerRunning{false};
std::atomic<bool> g_loadingFinished{true};
std::atomic<unsigned> g_pendingSequenceEvents{0};
std::array<std::atomic<s32>, 8> g_activeSoundIds{};
std::array<std::atomic<s32>, 8> g_activeSoundSequences{};
std::atomic<s32> g_readySoundSequence{-1}; // worker-published after slot reconciliation
SceUID g_audioWorkerThread = -1;
bool g_gameplayRenderEnabled = false;
std::atomic<unsigned> g_updateSoundCalls{0};
unsigned g_driverServiceCalls = 0;
unsigned g_audioDiagBudget = 24;

// Profiling only: these counters/timers never participate in emulation,
// scheduling, queue sizing, or command delivery.
unsigned g_audioPerfBudget = 16;
unsigned long long g_audioRenderChunks = 0;
unsigned long long g_audioQueueEmptyChunks = 0;
unsigned long long g_audioShortWrites = 0;
unsigned g_lastDspMixSerial = 0;

unsigned long long next_audio_trace()
{
    return g_audioTraceSerial.fetch_add(1, std::memory_order_relaxed) + 1;
}

void log_dsp_program_profile_if_changed()
{
    if constexpr (!LAGI_AUDIO_DIAGNOSTICS) return;
    const unsigned serial = static_cast<unsigned>(lagi_dsp_mix_serial);
    if (serial == 0 || serial == g_lastDspMixSerial)
        return;

    g_lastDspMixSerial = serial;
    LAGI_AUDIO_LOG(
        "[AzelAudioDSP] serial=%u seq=%d steps=%u fastPath=%u "
        "IWT=%u TWT=%u MRD=%u MWT=%u EWT=%u "
        "ADRL=%u FRCL=%u YRL=%u XINPUT=%u "
        "YFRC=%u YCOEF=%u YREG=%u "
        "shiftSat=%u shiftWrap=%u "
        "unpack=%u pack=%u noflR=%u noflW=%u\n",
        serial,
        static_cast<int>(g_sequenceNumber),
        static_cast<unsigned>(lagi_dsp_mix_steps),
        static_cast<unsigned>(lagi_dsp_fast_path),
        static_cast<unsigned>(lagi_dsp_mix_iwt),
        static_cast<unsigned>(lagi_dsp_mix_twt),
        static_cast<unsigned>(lagi_dsp_mix_mrd),
        static_cast<unsigned>(lagi_dsp_mix_mwt),
        static_cast<unsigned>(lagi_dsp_mix_ewt),
        static_cast<unsigned>(lagi_dsp_mix_adrl),
        static_cast<unsigned>(lagi_dsp_mix_frcl),
        static_cast<unsigned>(lagi_dsp_mix_yrl),
        static_cast<unsigned>(lagi_dsp_mix_xinput),
        static_cast<unsigned>(lagi_dsp_mix_yfrc),
        static_cast<unsigned>(lagi_dsp_mix_ycoef),
        static_cast<unsigned>(lagi_dsp_mix_yreg),
        static_cast<unsigned>(lagi_dsp_mix_satshift),
        static_cast<unsigned>(lagi_dsp_mix_wrapshift),
        static_cast<unsigned>(lagi_dsp_mix_unpack),
        static_cast<unsigned>(lagi_dsp_mix_pack),
        static_cast<unsigned>(lagi_dsp_mix_noflr),
        static_cast<unsigned>(lagi_dsp_mix_noflw));
}

bool push_audio_event(const AudioEvent& event)
{
    const unsigned write = g_audioEventWrite.load(std::memory_order_relaxed);
    const unsigned read = g_audioEventRead.load(std::memory_order_acquire);
    if (write - read >= kAudioEventCapacity) {
        LAGI_AUDIO_LOG(
            "[AzelAudio:%llu] audio event queue overflow type=%u\n",
            next_audio_trace(),
            static_cast<unsigned>(event.type));
        return false;
    }

    if(event.type==AudioEventType::E021Prepare || event.type==AudioEventType::E022Prepare ||
       (LAGI_BATTLE_AUDIO_STACK && (event.type==AudioEventType::LoadBanks || event.type==AudioEventType::StopBanks || event.type==AudioEventType::PopSequence)))
        g_pendingSequenceEvents.fetch_add(1,std::memory_order_release);
    g_audioEvents[write & kAudioEventMask] = event;
    g_audioEventWrite.store(write + 1, std::memory_order_release);
    return true;
}

bool peek_audio_event(AudioEvent& event)
{
    const unsigned read = g_audioEventRead.load(std::memory_order_relaxed);
    const unsigned write = g_audioEventWrite.load(std::memory_order_acquire);
    if (read == write)
        return false;

    event = g_audioEvents[read & kAudioEventMask];
    return true; // retain ring head until the worker accepts the event
}

void reset_active_sounds()
{
    for (auto& sound : g_activeSounds) {
        sound.soundIndex = -1;
        sound.volume = 0x80;
        sound.stopped=false;
    }
    for (unsigned i=0;i<g_activeSoundIds.size();++i) {
        g_activeSoundIds[i].store(-1, std::memory_order_release);
        g_activeSoundSequences[i].store(-1, std::memory_order_release);
    }
}

void ensure_output_stream()
{
    if (lagi::audio::movieOwnsOutput.load(std::memory_order_acquire)) return;
    if (!lagi::platform::audio::pcm_stream_active()) {
        if (lagi::platform::audio::start_pcm_stream(kScspRate, 2)) {
            LAGI_AUDIO_LOG(
                "[AzelAudio:%llu] SCSP output opened rate=%u stereo\n",
                next_audio_trace(), kScspRate);
        } else {
            LAGI_AUDIO_LOG(
                "[AzelAudio:%llu] SCSP output open FAILED\n",
                next_audio_trace());
        }
    }
}

void queue_command(
    u8 type,
    u8 p1 = 0,
    u8 p2 = 0,
    u8 p3 = 0,
    u8 p4 = 0,
    u8 p5 = 0)
{
    ScspCommand command{};
    command.bytes[0] = static_cast<s8>(type);
    command.bytes[2] = static_cast<s8>(p1);
    command.bytes[3] = static_cast<s8>(p2);
    command.bytes[4] = static_cast<s8>(p3);
    command.bytes[5] = static_cast<s8>(p4);
    command.bytes[6] = static_cast<s8>(p5);
    g_commands.push_back(command);
}

void write_driver_command(const ScspCommand& command, unsigned slot)
{
    const unsigned outputOffset = 0x700u + 0x10u * slot;
    for (unsigned i = 0; i < 16; ++i) {
        m68k_write_memory_8(
            outputOffset + i,
            static_cast<unsigned char>(command.bytes[i]));
    }
}

sSaturnPtr player_sound_bank_config(const sSequenceConfig* config)
{
    switch (config ? config->mD_playerSoundTypes : 0) {
    case 0:
        if (mainGameState.gameStats.m1_dragonLevel > 8)
            return readSaturnEA(gCommonFile->getSaturnPtr(0x213D90));
        return readSaturnEA(
            gCommonFile->getSaturnPtr(0x213D90) +
            mainGameState.gameStats.m1_dragonLevel * 4);
    case 1:
        return gCommonFile->getSaturnPtr(0x213DC0);
    case 2:
        return gCommonFile->getSaturnPtr(0x213DE4);
    default:
        return sSaturnPtr();
    }
}

// Step 2B: observe the actual boot DSP executable in worker-owned sound RAM.
 // Read only at load/transition boundaries; never hash in the sample loop.
std::size_t g_dspImageOffset=0, g_dspImageBytes=0;
std::uint32_t g_dspImageLoadedHash=0;
std::uint32_t dsp_image_hash(const void* data,std::size_t bytes)
{
    const auto* p=static_cast<const unsigned char*>(data);
    std::uint32_t hash=2166136261u;
    for(std::size_t i=0;i<bytes;++i)hash=(hash^p[i])*16777619u;
    return hash;
}
void trace_dsp_image(const char* phase)
{
    if constexpr (!LAGI_AUDIO_DIAGNOSTICS) return;
    if(!g_dspImageBytes)return;
    const auto hash=dsp_image_hash(sat_ram+g_dspImageOffset,g_dspImageBytes);
    LAGI_AUDIO_LOG(
        "[LagiDSPImage] phase=%s seq=%d load=%d pc=%06X offset=%05X bytes=%u loaded=%08X live=%08X match=%u mproHash=%08X\n",
        phase,int(g_sequenceNumber),int(g_loadingState),
        unsigned(m68k_get_reg(nullptr,M68K_REG_PC)),unsigned(g_dspImageOffset),
        unsigned(g_dspImageBytes),unsigned(g_dspImageLoadedHash),unsigned(hash),
        unsigned(hash==g_dspImageLoadedHash),unsigned(lagi_dsp_selected_hash));
}
bool load_sound_file_list(sSaturnPtr config)
{
    if (config.isNull())
        return false;

    while (readSaturnU32(config)) {
        const std::string filename =
            readSaturnString(readSaturnEA(config + 0));
        const u32 destination = readSaturnU32(config + 4);
        if constexpr(LAGI_BATTLE_AUDIO_STACK){
            g_bankResidency.select_disc(lagi::disc::selected_disc());
            if(g_bankResidency.contains(filename,destination)){
                if(g_bankResidency.verify(filename,destination,sat_ram,sizeof(sat_ram))){
                    if(lagi::NativeAudioBankResidency::is_dsp(filename))
                        LAGI_AUDIO_LOG("[LagiDSPBank] file=%s dest=%08X status=resident-verified\n",filename.c_str(),unsigned(destination));
                    config+=0xC;continue;
                }
                LAGI_AUDIO_LOG("[LagiDSPBank] file=%s dest=%08X status=modified-reload\n",filename.c_str(),unsigned(destination));
            }
        }
        if (destination < 0x25A00000u ||
            destination - 0x25A00000u >= sizeof(sat_ram)) {
            LAGI_AUDIO_LOG(
                "[AzelAudio:%llu] SCSP invalid load destination file=%s dest=%08X\n",
                next_audio_trace(), filename.c_str(),
                static_cast<unsigned>(destination));
            return false;
        }

        const u32 offset = destination - 0x25A00000u;
        std::vector<std::uint8_t> data;
        if (!lagi::disc::read_file(filename.c_str(), data) ||
            data.empty() ||
            static_cast<std::size_t>(offset) + data.size() > sizeof(sat_ram)) {
            LAGI_AUDIO_LOG(
                "[AzelAudio:%llu] SCSP missing/oversize bank file=%s dest=%05X size=%u\n",
                next_audio_trace(), filename.c_str(),
                static_cast<unsigned>(offset),
                static_cast<unsigned>(data.size()));
            return false;
        }

        std::memcpy(sat_ram + offset, data.data(), data.size());
        if(LAGI_AUDIO_DIAGNOSTICS && filename=="A5DSP.EXB") {
            g_dspImageOffset=offset; g_dspImageBytes=data.size();
            g_dspImageLoadedHash=dsp_image_hash(data.data(),data.size());
            trace_dsp_image("image-loaded");
        }
        if constexpr(LAGI_BATTLE_AUDIO_STACK)g_bankResidency.loaded(filename,destination,data.size(),data.data());
        LAGI_AUDIO_LOG(
            "[AzelAudio:%llu] SCSP loaded %s -> %05X bytes=%u\n",
            next_audio_trace(), filename.c_str(),
            static_cast<unsigned>(offset),
            static_cast<unsigned>(data.size()));
        config += 0xC;
    }
    return true;
}

bool load_current_banks()
{
    if (!g_sequence)
        return false;

    trace_dsp_image("before-bank-copy");
    const bool sequenceOk = load_sound_file_list(g_sequence->m0);
    const auto playerConfig=player_sound_bank_config(g_sequence);
    const bool playerOk=load_sound_file_list(playerConfig);
    g_morphPlayerReady=false;
    // Confirm the actually loaded player list, not a guessed scene ID.
    if(sequenceOk && playerOk && !playerConfig.isNull() &&
        readSaturnU32(playerConfig) && readSaturnU32(playerConfig+12)){
        const auto sequenceName=readSaturnString(readSaturnEA(playerConfig));
        const auto sampleName=readSaturnString(readSaturnEA(playerConfig+12));
        const bool route=(sequenceName=="DRG_SE.SEQ" && sampleName=="DRG1SE.BIN") ||
            (sequenceName=="EDGE_SE.SEQ" && sampleName=="EDGE_SE.BIN");
        g_morphPlayerReady=route && readSaturnU32(playerConfig+4)==0x25A0D000u &&
            readSaturnU32(playerConfig+16)==0x25A0D500u;
        if constexpr(LAGI_BATTLE_AUDIO_STACK)
            g_morphPlayerReady=g_morphPlayerReady &&
                g_bankResidency.contains(sequenceName,0x25A0D000u) &&
                g_bankResidency.contains(sampleName,0x25A0D500u);
    }
    trace_dsp_image("after-bank-copy");

    LAGI_AUDIO_LOG(
        "[AzelAudio:%llu] SCSP banks sequence=%d sequenceOk=%d playerOk=%d\n",
        next_audio_trace(), static_cast<int>(g_sequenceNumber),
        sequenceOk ? 1 : 0, playerOk ? 1 : 0);
    return sequenceOk && playerOk;
}

// COMMON sequence records contain mA local sound configurations, four bytes
// each. Never interpret a stale field ID as the following sequence's table.
sSaturnPtr config_for_sequence_sound(const sSequenceConfig* sequence,s16 sound)
{
    if(sound<0 || !gCommonFile)return sSaturnPtr();
    if(sound>=100){
        if(!sequence || sound-100>=sequence->mA || sequence->m4_soundConfigs.isNull())return sSaturnPtr();
        return sequence->m4_soundConfigs+u32(sound-100)*4u;
    }
    return gCommonFile->getSaturnPtr(0x02131C4)+u32(sound)*4u;
}

sSaturnPtr transition_sound_config(s16 sound)
{
    return config_for_sequence_sound(g_previousSequence,sound);
}

bool same_sound_route(sSaturnPtr oldConfig,sSaturnPtr newConfig,unsigned slot)
{
    if(oldConfig.isNull() || newConfig.isNull())return false;
    const int bank=readSaturnS8(oldConfig);
    return bank>=0 && bank<8 && bank==readSaturnS8(newConfig) &&
        readSaturnS8(oldConfig+1)==readSaturnS8(newConfig+1) &&
        readSaturnS8(oldConfig+3)==int(slot) && readSaturnS8(newConfig+3)==int(slot);
}

void stop_changed_sequence_banks()
{
    g_bankResidency.select_disc(lagi::disc::selected_disc());
    auto config=g_sequence->m0;
    while(!config.isNull() && readSaturnU32(config)){
        const auto name=readSaturnString(readSaturnEA(config));
        if(!g_bankResidency.contains(name,readSaturnU32(config+4)))
            g_stoppedBankMask|=static_cast<u8>(readSaturnU32(config+8));
        config+=0xC;
    }
    g_stoppedSlotMask=0;
    for(unsigned slot=0;slot<8;++slot){
        const auto sound=g_transitionSounds[slot].soundIndex;
        if(sound<0)continue;
        const auto oldConfig=transition_sound_config(sound);
        const int bank=oldConfig.isNull() ? -1 : readSaturnS8(oldConfig);
        const auto nextConfig=config_for_sequence_sound(g_sequence,sound);
        const bool changed=bank<0 || bank>=8 || (g_stoppedBankMask&(1u<<bank)) ||
            !same_sound_route(oldConfig,nextConfig,slot);
        if(!changed)continue;
        g_stoppedSlotMask|=static_cast<u8>(1u<<slot);
        if(lagi::native_audio_bank_playing(static_cast<u16>(m68k_read_memory_16(0x780+2*slot))))
            queue_command(0x02,static_cast<u8>(slot));
    }
    LAGI_AUDIO_LOG("[BattleAudio] stoppedBankMask=%02X stoppedSlotMask=%02X\n",unsigned(g_stoppedBankMask),unsigned(g_stoppedSlotMask));
}

bool changed_sequence_banks_stopped()
{
    for(unsigned slot=0;slot<8;++slot){
        if((g_stoppedSlotMask&(1u<<slot)) &&
            lagi::native_audio_bank_playing(static_cast<u16>(m68k_read_memory_16(0x780+2*slot))))return false;
    }
    return true;
}

void submit_sound_request(const PendingSound& request);
void reconcile_transition_sounds()
{
    // Rebuild ownership from physical slots whose actual routes survived the
    // transfer. Never relabel the entire old active array as the new sequence.
    for(unsigned slot=0;slot<g_activeSounds.size();++slot){
        const auto old=g_transitionSounds[slot];
        const auto oldConfig=transition_sound_config(old.soundIndex);
        const auto nextConfig=config_for_sequence_sound(g_sequence,old.soundIndex);
        const int bank=oldConfig.isNull() ? -1 : readSaturnS8(oldConfig);
        const bool keep=old.soundIndex>=0 && !old.stopped && bank>=0 && bank<8 &&
            !(g_stoppedBankMask&(1u<<bank)) && !(g_stoppedSlotMask&(1u<<slot)) &&
            same_sound_route(oldConfig,nextConfig,slot);
        g_activeSounds[slot]=keep ? old : ActiveSound{};
        // Driver/loader reset volume sentinel for subsequent commands.
        g_activeSounds[slot].volume=0x80;
        g_activeSoundSequences[slot].store(keep?g_sequenceNumber:-1,std::memory_order_release);
        g_activeSoundIds[slot].store(keep?old.soundIndex:-1,std::memory_order_release);
    }
}

void replay_restored_sequence()
{
    if(!g_resumeAfterLoad)return;
    g_resumeAfterLoad=false;
    // Immutable snapshot: submit_sound_request updates live slots. Prefer a
    // candidate whose saved slot equals its destination, then allow remaps.
    const auto saved=g_resumeSounds;
    u8 handled=0;
    for(unsigned pass=0;pass<2;++pass){
        for(unsigned source=0;source<saved.size();++source){
            const auto sound=saved[source].soundIndex;
            if(sound<0 || saved[source].stopped)continue;
            const auto config=config_for_sequence_sound(g_sequence,sound);
            if(config.isNull()){
                if(pass==0)LAGI_AUDIO_LOG("[LagiSoundReplay] seq=%d sound=%d savedSlot=%u action=invalid-id\n",int(g_sequenceNumber),int(sound),source);
                continue;
            }
            const int bank=readSaturnS8(config),slot=readSaturnS8(config+3);
            if(bank<0 || bank>=8 || slot<0 || slot>=8 ||
                readSaturnS8(config+2)==0 || (pass==0)!=(source==unsigned(slot)) ||
                (handled&(1u<<slot)))continue;
            handled|=static_cast<u8>(1u<<slot);
            // A persistent sound already surviving in this physical slot
            // needs no restart. Otherwise replay only the original +2 flag.
            if(g_activeSounds[slot].soundIndex==sound && !g_activeSounds[slot].stopped)continue;
            LAGI_AUDIO_LOG("[LagiSoundReplay] seq=%d sound=%d savedSlot=%u control=%d bank=%d action=start\n",int(g_sequenceNumber),int(sound),source,slot,bank);
            submit_sound_request(PendingSound{sound,1,0x7F,0});
        }
    }
}

bool advance_loading_state(unsigned& commandSlot)
{
    if (!g_sequence || g_loadingState < 0)
        return false;

    switch (g_loadingState) {
    case 0: {
        if constexpr(LAGI_BATTLE_AUDIO_STACK)g_stoppedBankMask=0xFF; // driver stops every sequence
        trace_dsp_image("before-dsp-init");
        // Match Azel updateSoundLoadingState(): loader commands are written
        // directly into the current 8-entry mailbox before queued SFX/fades.
        ScspCommand command{};
        command.bytes[0] = 0x10;
        command.bytes[2] = 1; // stop sequences
        command.bytes[3] = 1; // stop PCM
        command.bytes[4] = 1; // stop CD-DA
        command.bytes[5] = 1; // init DSP
        command.bytes[6] = 1; // init mixer
        write_driver_command(command, commandSlot++);
        g_loadingState = 1;
        return true;
    }
    case 1: {
        trace_dsp_image("before-area-map");
        if constexpr(LAGI_BATTLE_AUDIO_STACK){
            const int area=g_sequence->m8_areaMapIndex;
            const auto evicted=g_bankResidency.activate_area(area);
            LAGI_AUDIO_LOG("[LagiDSPResidency] area=%d known=%u evicted=%u\n",
                area,unsigned(g_bankResidency.known_area(area)),unsigned(evicted));
        }
        ScspCommand command{};
        command.bytes[0] = 0x08; // area-map change
        command.bytes[2] =
            static_cast<s8>(g_sequence->m8_areaMapIndex);
        write_driver_command(command, commandSlot++);
        g_loadingState = 2;
        return true;
    }
    case 2:
        // Default retains its prior no-op; experimental battle execution uses
        // original 0602B790's residency mask and old-sequence sound configs.
        if constexpr(LAGI_BATTLE_AUDIO_STACK)stop_changed_sequence_banks();
        g_loadingState = 3;
        return false;
    case 3:
        // 0602B8EC waits only for playing banks selected by the mask.
        if constexpr(LAGI_BATTLE_AUDIO_STACK)if(!changed_sequence_banks_stopped())return false;
        g_loadingState = 4;
        return false;
    case 4:
        // Upstream performs the disc-to-sound-RAM transfer from updateSound()
        // while the interrupt side waits in state 4.
        if constexpr(LAGI_BATTLE_AUDIO_STACK){if(!load_current_banks())return false;}
        else load_current_banks();
        g_loadingState = 5;
        return false;
    case 5: {
        trace_dsp_image("before-effect-change");
        ScspCommand command{};
        command.bytes[0] = static_cast<s8>(0x83); // effect change
        command.bytes[2] = 0;
        write_driver_command(command, commandSlot++);
        g_loadingState = 6;
        return true;
    }
    case 6: {
        trace_dsp_image("before-mixer-change");
        ScspCommand command{};
        command.bytes[0] = static_cast<s8>(0x87); // mixer change
        command.bytes[2] = 0;
        write_driver_command(command, commandSlot++);
        g_loadingState = 7;
        return true;
    }
    case 7:
        for (unsigned i = 0; i < g_sequence->mC_numMapEntries; ++i)
            m68k_write_memory_8(0x504u + 8u * i, 0x80);
        g_loadingState = 8;
        return false;
    case 8:
        trace_dsp_image("sequence-ready");
        g_loadingState = -1;
        if constexpr(LAGI_BATTLE_AUDIO_STACK){
            reconcile_transition_sounds();
            replay_restored_sequence();
            g_stoppedBankMask=0;g_stoppedSlotMask=0;
        }
        g_readySoundSequence.store(g_sequenceNumber,std::memory_order_release);
        g_loadingFinished.store(true, std::memory_order_release);
        LAGI_AUDIO_LOG(
            "[AzelAudio:%llu] SCSP sequence=%d ready\n",
            next_audio_trace(), static_cast<int>(g_sequenceNumber));
        return false;
    default:
        g_loadingState = -1;
        g_loadingFinished.store(true, std::memory_order_release);
        return false;
    }
}

void service_driver_commands()
{
    if (!g_scspInitialized)
        return;

    if constexpr (LAGI_AUDIO_DIAGNOSTICS) ++g_driverServiceCalls;

    const u8 timing = static_cast<u8>(m68k_read_memory_8(0x4E0));
    if (LAGI_AUDIO_DIAGNOSTICS && g_audioDiagBudget != 0 &&
        (g_driverServiceCalls <= 12 || g_loadingState >= 0)) {
        --g_audioDiagBudget;
        LAGI_AUDIO_LOG(
            "[AzelAudioDiag] service=%u update=%u load=%d pc=%06X "
            "flag4E0=%02X flag4E1=%02X cmds=%u pending=%u queued=%u\n",
            g_driverServiceCalls,
            g_updateSoundCalls.load(std::memory_order_relaxed),
            static_cast<int>(g_loadingState),
            static_cast<unsigned>(m68k_get_reg(nullptr, M68K_REG_PC)),
            static_cast<unsigned>(timing),
            static_cast<unsigned>(m68k_read_memory_8(0x4E1)),
            static_cast<unsigned>(g_commands.size()),
            static_cast<unsigned>(g_pendingSounds.size()),
            static_cast<unsigned>(
                lagi::platform::audio::queued_pcm_frames()));
    }

    // Upstream Azel only advances the loading state or writes a new mailbox
    // after the 68K clears bit 7 of the timing flag.
    if ((timing & 0x80u) != 0u)
        return;

    unsigned commandSlot = 0;
    const bool loaderWroteCommand =
        advance_loading_state(commandSlot);

    // Exactly like updateSoundInterrupt(), loader traffic gets first use of
    // the mailbox and normal queued commands fill the remaining slots.
    const unsigned available = 8u - commandSlot;
    const unsigned count = static_cast<unsigned>(
        std::min<std::size_t>(available, g_commands.size()));
    for (unsigned i = 0; i < count; ++i)
        write_driver_command(g_commands[i], commandSlot + i);

    if (count != 0u)
        g_commands.erase(g_commands.begin(), g_commands.begin() + count);

    if (loaderWroteCommand || count != 0u)
        m68k_write_memory_8(0x4E0, timing | 0x80u);
}

sSaturnPtr sound_config_for(s16 soundIndex)
{
    return config_for_sequence_sound(g_sequence,soundIndex);
}

s32 find_active_sound(s32 soundIndex)
{
    for (unsigned i = 0; i < g_activeSounds.size(); ++i) {
        if (g_activeSounds[i].soundIndex == soundIndex && !g_activeSounds[i].stopped)
            return static_cast<s32>(i);
    }
    return -1;
}

void submit_sound_request(const PendingSound& request)
{
    if (!g_sequence || request.soundIndex < 0)
        return;

    if((g_sequenceNumber==11 || g_sequenceNumber==15 || g_sequenceNumber==12 || g_sequenceNumber==16) &&
       (request.soundIndex==0x70 || request.soundIndex==0x75 ||
        request.soundIndex==0x69 || request.soundIndex==0x6c)) {
        const auto config=sound_config_for(static_cast<s16>(request.soundIndex));
        lagi::platform::logging::writef("[A7Sound] sequence=%d sound=%d command=%d slot=%d\n",
            int(g_sequenceNumber),int(request.soundIndex),int(request.bankIndex),
            config.isNull()?-1:int(readSaturnS8(config+3)));
    }
    if (request.bankIndex == 1) {
        const sSaturnPtr config =
            sound_config_for(static_cast<s16>(request.soundIndex));
        if (config.isNull())
            return;

        const s8 sequenceDataBank = readSaturnS8(config + 0);
        const s8 soundNumber = readSaturnS8(config + 1);
        const s8 soundControlId = readSaturnS8(config + 3);
        if (sequenceDataBank < 0 || sequenceDataBank >= 8)
            return;
        if (soundControlId < 0 || soundControlId >= 8)
            return;

        // Native sequence state and 0x780 status words are indexed by the
        // playback control slot (config +3), not the shared data bank (+0).
        // Multiple simultaneous sounds can use the same data bank.
        ActiveSound& active =
            g_activeSounds[static_cast<unsigned>(soundControlId)];
        if (request.volume != active.volume) {
            queue_command(
                0x05,
                static_cast<u8>(soundControlId),
                static_cast<u8>(request.volume),
                0);
            active.volume = static_cast<s16>(request.volume);
        }

        queue_command(
            0x01,
            static_cast<u8>(soundControlId),
            static_cast<u8>(sequenceDataBank),
            static_cast<u8>(soundNumber));
        active.soundIndex = static_cast<s16>(request.soundIndex);
        active.stopped=false;
        g_activeSoundSequences[static_cast<unsigned>(soundControlId)].store(
            g_sequenceNumber, std::memory_order_release);
        g_activeSoundIds[static_cast<unsigned>(soundControlId)].store(
            request.soundIndex, std::memory_order_release);

        LAGI_AUDIO_LOG(
            "[AzelAudio:%llu] SCSP start sound=%d control=%d seqBank=%d seqSound=%d vol=%d\n",
            next_audio_trace(),
            static_cast<int>(request.soundIndex),
            static_cast<int>(soundControlId),
            static_cast<int>(sequenceDataBank),
            static_cast<int>(soundNumber),
            static_cast<int>(request.volume));
        return;
    }

    const s32 found = find_active_sound(request.soundIndex);
    if (found < 0)
        return;

    switch (request.bankIndex) {
    case 2:
        queue_command(0x02,static_cast<u8>(found));
        // No longer a logical owner; keep the physical route for loader wait.
        g_activeSounds[static_cast<unsigned>(found)].stopped=true;
        g_activeSoundIds[static_cast<unsigned>(found)].store(-1,std::memory_order_release);
        g_activeSoundSequences[static_cast<unsigned>(found)].store(-1,std::memory_order_release);
        break;
    case 3:
    case 4:
        queue_command(
            static_cast<u8>(request.bankIndex),
            static_cast<u8>(found));
        break;
    case 5:
        queue_command(
            0x05,
            static_cast<u8>(found),
            static_cast<u8>(request.volume),
            static_cast<u8>(request.arg));
        g_activeSounds[static_cast<unsigned>(found)].volume =
            static_cast<s16>(request.volume);
        break;
    default:
        break;
    }
}

void service_pending_sounds()
{
    if (g_loadingState >= 0 || !g_sequence)
        return;

    for (const PendingSound& request : g_pendingSounds)
        submit_sound_request(request);
    g_pendingSounds.clear();
}

#include "lagi_morph_audio_worker.inc"

void clock_scsp_discard(bool throttle = true);
void render_scsp_audio()
{
    // EPK PCM owns an independent lane, including after fade-all has muted
    // gameplay synthesis. Keep driver clocks running without leaking old BGM.
    if ((!g_gameplayRenderEnabled || !g_sequence) && (g_cutscenePCM.active() || g_cdda.active())) {
        ensure_output_stream();
        if (lagi::platform::audio::pcm_stream_active() &&
            lagi::platform::audio::queued_pcm_frames() < kTargetQueuedFrames) {
            if (g_scspInitialized && g_sequence) clock_scsp_discard(false);
            std::fill(g_mixBuffer.begin(), g_mixBuffer.end(), 0);
            g_cutscenePCM.mix(g_mixBuffer.data(), kRenderChunkFrames, kScspRate);
            g_cdda.mix(g_mixBuffer.data(), kRenderChunkFrames);
            lagi::platform::audio::write_pcm_frames(g_mixBuffer.data(), kRenderChunkFrames);
        }
        return;
    }
    if (!g_scspInitialized || !g_sequence)
        return;

    ensure_output_stream();
    if (!lagi::platform::audio::pcm_stream_active())
        return;

    /*
     * Render at most one 256-frame quantum per worker iteration.
     *
     * When SCSP synthesis is slower than real time, an unbounded "fill to
     * target" loop can monopolize CPU2 forever: queued audio drains faster
     * than we can replenish it, so control never returns to
     * process_audio_events(). That makes newly enqueued SFX wait seconds.
     *
     * The outer worker loop immediately comes back here while the queue is
     * below target, so this does not add a sleep or alter emulation timing; it
     * only guarantees event/command service between render quanta.
     */
    if (lagi::platform::audio::queued_pcm_frames() <
        kTargetQueuedFrames) {
        if constexpr (LAGI_AUDIO_DIAGNOSTICS) ++g_audioRenderChunks;

        // Profile only a small, bounded set of chunks after each bank load,
        // plus one sparse steady-state sample. Sampling 1/8 of frames keeps
        // timer overhead low while preserving the exact emulation order.
        const bool profileChunk =
            LAGI_AUDIO_DIAGNOSTICS && (g_audioPerfBudget != 0 ||
            ((g_audioRenderChunks & 0xFFu) == 0u));
        std::uint64_t renderStartUs = 0;
        std::uint64_t sampledM68kUs = 0;
        std::uint64_t sampledScspUs = 0;
        std::uint64_t sampledDspUs = 0;
        ScspSlotProfile slotProfile{};
        unsigned sampledFrames = 0;
        unsigned sampledDspBackends[4]{};
        if (profileChunk)
            renderStartUs = sceKernelGetSystemTimeWide();

        const unsigned queuedBefore = LAGI_AUDIO_DIAGNOSTICS ?
            static_cast<unsigned>(lagi::platform::audio::queued_pcm_frames()) : 0;
        if (LAGI_AUDIO_DIAGNOSTICS && queuedBefore == 0)
            ++g_audioQueueEmptyChunks;

        int peak = 0;
        for (unsigned i = 0; i < kRenderChunkFrames; ++i) {
            const bool profileSample =
                profileChunk && ((i & 7u) == 0u);
            std::uint64_t t = 0;
            if (profileSample)
                t = sceKernelGetSystemTimeWide();

            m68k_execute(kM68kCyclesPerSample);

            if (profileSample) {
                sampledM68kUs += sceKernelGetSystemTimeWide() - t;
            }

            stereo_sample_t sample{};
            std::uint64_t scspElapsedUs = 0;
            if (profileSample) {
                sample_scsp_slot_profile(slotProfile);
                lagi_dsp_profile_last_us = 0;
                lagi_dsp_profile_sample = 1;
                t = sceKernelGetSystemTimeWide();
            }
            SCSP_Update(nullptr, nullptr, &sample);
            if (profileSample) {
                scspElapsedUs = sceKernelGetSystemTimeWide() - t;
                lagi_dsp_profile_sample = 0;
            }
            log_dsp_program_profile_if_changed();

            if (profileSample) {
                sampledScspUs += scspElapsedUs;
                sampledDspUs +=
                    static_cast<std::uint64_t>(lagi_dsp_profile_last_us);
                if (lagi_dsp_profile_backend_last < 4)
                    ++sampledDspBackends[lagi_dsp_profile_backend_last];
                ++sampledFrames;
            }

            g_mixBuffer[i * 2 + 0] = sample.l;
            g_mixBuffer[i * 2 + 1] = sample.r;
            if constexpr (LAGI_AUDIO_DIAGNOSTICS) {
                const int al = sample.l < 0 ? -static_cast<int>(sample.l) : static_cast<int>(sample.l);
                const int ar = sample.r < 0 ? -static_cast<int>(sample.r) : static_cast<int>(sample.r);
                peak = std::max(peak, std::max(al, ar));
            }
        }

        if (profileChunk) {
            const std::uint64_t renderUs =
                sceKernelGetSystemTimeWide() - renderStartUs;
            const std::uint64_t scale =
                sampledFrames != 0 ? (kRenderChunkFrames / sampledFrames) : 0;
            const std::uint64_t estimatedM68kUs =
                sampledM68kUs * scale;
            const std::uint64_t estimatedScspUs =
                sampledScspUs * scale;
            const std::uint64_t estimatedDspUs =
                sampledDspUs * scale;
            const std::uint64_t estimatedSlotUs =
                estimatedScspUs > estimatedDspUs
                    ? estimatedScspUs - estimatedDspUs
                    : 0;

            if (g_audioPerfBudget != 0)
                --g_audioPerfBudget;

            LAGI_AUDIO_LOG(
                "[AzelAudioPerf] tUs=%llu seq=%d chunk=%llu frames=%u "
                "queued=%u peak=%d total=%lluus budget=%lluus "
                "m68k=%lluus scsp=%lluus slots=%lluus dsp=%lluus "
                "dspSteps=%d dspHash=%08X dspBackend=%u dspBackendSamples=%u,%u,%u,%u "
                "samples=%u activeAvg=%u activeMax=%u "
                "pcm8=%u pcm16=%u nonPcm=%u plfo=%u alfo=%u mod=%u "
                "ring=%u dspSend=%u direct=%u efReturn=%u "
                "emptyChunks=%llu shortWrites=%llu\n",
                static_cast<unsigned long long>(renderStartUs + renderUs),
                static_cast<int>(g_sequenceNumber),
                g_audioRenderChunks,
                kRenderChunkFrames,
                queuedBefore,
                peak,
                static_cast<unsigned long long>(renderUs),
                static_cast<unsigned long long>(
                    (1000000ull * kRenderChunkFrames) / kScspRate),
                static_cast<unsigned long long>(estimatedM68kUs),
                static_cast<unsigned long long>(estimatedScspUs),
                static_cast<unsigned long long>(estimatedSlotUs),
                static_cast<unsigned long long>(estimatedDspUs),
                static_cast<int>(SCSP.DSP.LastStep),
                static_cast<unsigned>(lagi_dsp_selected_hash),
                static_cast<unsigned>(lagi_dsp_profile_backend_last),
                sampledDspBackends[0],
                sampledDspBackends[1],
                sampledDspBackends[2],
                sampledDspBackends[3],
                sampledFrames,
                sampled_average(slotProfile.active, slotProfile.samples),
                slotProfile.activeMax,
                sampled_average(slotProfile.pcm8, slotProfile.samples),
                sampled_average(slotProfile.pcm16, slotProfile.samples),
                sampled_average(slotProfile.nonPcm, slotProfile.samples),
                sampled_average(slotProfile.plfo, slotProfile.samples),
                sampled_average(slotProfile.alfo, slotProfile.samples),
                sampled_average(slotProfile.modulation, slotProfile.samples),
                sampled_average(slotProfile.ringWrites, slotProfile.samples),
                sampled_average(slotProfile.dspSends, slotProfile.samples),
                sampled_average(slotProfile.directSends, slotProfile.samples),
                sampled_average(slotProfile.effectReturns, slotProfile.samples),
                g_audioQueueEmptyChunks,
                g_audioShortWrites);
        }

        if (LAGI_AUDIO_DIAGNOSTICS && g_audioDiagBudget != 0) {
            --g_audioDiagBudget;
            LAGI_AUDIO_LOG(
                "[AzelAudioDiag] render pc=%06X flag4E0=%02X peak=%d queuedBefore=%u load=%d\n",
                static_cast<unsigned>(m68k_get_reg(nullptr, M68K_REG_PC)),
                static_cast<unsigned>(m68k_read_memory_8(0x4E0)),
                peak,
                queuedBefore,
                static_cast<int>(g_loadingState));
        }

        g_cutscenePCM.mix(g_mixBuffer.data(), kRenderChunkFrames, kScspRate);
        g_cdda.mix(g_mixBuffer.data(), kRenderChunkFrames);
        const std::size_t written =
            lagi::platform::audio::write_pcm_frames(
                g_mixBuffer.data(), kRenderChunkFrames);
        if (written != kRenderChunkFrames) {
            if constexpr (LAGI_AUDIO_DIAGNOSTICS) ++g_audioShortWrites;
            LAGI_AUDIO_LOG(
                "[AzelAudioPerf] PCM short write requested=%u written=%u "
                "queued=%u shortWrites=%llu\n",
                kRenderChunkFrames,
                static_cast<unsigned>(written),
                static_cast<unsigned>(
                    lagi::platform::audio::queued_pcm_frames()),
                g_audioShortWrites);
            return;
        }

        // The 68K may have acknowledged a command while this block rendered.
        service_driver_commands();
    }
}

void clock_scsp_discard(bool throttle)
{
    // Movies own SceAudioOut, but the Saturn sound CPU must continue running.
    // Advance one small audio-time slice and discard the generated PCM so the
    // 68K can acknowledge mailbox commands and complete fades/stops.
    constexpr unsigned kDiscardFrames = 256;
    for (unsigned i = 0; i < kDiscardFrames; ++i) {
        m68k_execute(kM68kCyclesPerSample);
        stereo_sample_t sample{};
        SCSP_Update(nullptr, nullptr, &sample);
        log_dsp_program_profile_if_changed();
    }

    service_driver_commands();

    // 256 frames at 44.1 kHz is ~5.8 ms. Account approximately for the work
    // above while avoiding a busy-spin on CPU2 during FMV playback.
    if (throttle) sceKernelDelayThread(5000);
}

void worker_load_banks(s32 musicNumber, s32 mode)
{
    int nativeLoadState=0;
    if constexpr(LAGI_BATTLE_AUDIO_STACK){
        const int returnOffset=g_sequence ? static_cast<s8>(g_sequence->mE) : 0;
        if(musicNumber>=0 && static_cast<std::size_t>(musicNumber)>=SoundDataTable.size()){
            g_loadingFinished.store(true,std::memory_order_release);return;
        }
        const int comparison=g_sequenceStack.entries[g_sequenceStack.index].marked ?
            g_sequenceStack.entries[g_sequenceStack.index].sequence+returnOffset : g_sequenceNumber;
        if(musicNumber>=0){
            const int previousArea=comparison>=0 && std::size_t(comparison)<SoundDataTable.size() ? SoundDataTable[comparison].m8_areaMapIndex : -1;
            nativeLoadState=lagi::native_audio_load_state(comparison,previousArea,musicNumber,SoundDataTable[musicNumber].m8_areaMapIndex);
        }
        auto liveSounds=g_activeSounds;
        for(auto& sound:liveSounds)if(sound.stopped)sound=ActiveSound{};
        if(!g_sequenceStack.load(musicNumber,mode,returnOffset,liveSounds)){
            LAGI_AUDIO_LOG("[BattleAudio] sequence stack full\n");
            g_loadingFinished.store(true,std::memory_order_release);return;
        }
        g_resumeAfterLoad=false;
        g_previousSequence=g_sequence;g_transitionSounds=g_activeSounds;g_stoppedBankMask=0;g_stoppedSlotMask=0;
    }
    if(musicNumber<0 || musicNumber!=g_sequenceNumber || nativeLoadState!=8)
        g_morphPlayerReady=false;
    if (musicNumber < 0) {
        g_sequence = nullptr;
        g_sequenceNumber = -1;
        g_readySoundSequence.store(-1,std::memory_order_release);
        g_loadingState = -1;
        g_loadingFinished.store(true, std::memory_order_release);
        g_pendingSounds.clear();
        reset_active_sounds();
        g_gameplayRenderEnabled = false;
        for (u8 i = 0; i < 8; ++i)
            queue_command(0x02, i);
        return;
    }

    const std::size_t index = static_cast<std::size_t>(musicNumber);
    if (index >= SoundDataTable.size())
        return;

    g_readySoundSequence.store(-1,std::memory_order_release);
    g_sequence = &SoundDataTable[index];
    g_sequenceNumber = musicNumber;
    g_loadingState = nativeLoadState;
    g_audioDiagBudget = 24;
    g_audioPerfBudget = 16;
    g_loadingFinished.store(false, std::memory_order_release);
    g_pendingSounds.clear();
    if constexpr(LAGI_BATTLE_AUDIO_STACK){for(auto& sound:g_activeSounds)sound.volume=0x80;}
    else reset_active_sounds();
    g_gameplayRenderEnabled = true;
    // Open only inside the render quantum's OutputLease. A bank-load event
    // must not race CPK's claim and replace its physical output port.

    LAGI_AUDIO_LOG(
        "[AzelAudio:%llu] worker accepted sequence=%d mode=%d cpu=%d staleCmds=%u\n",
        next_audio_trace(),
        static_cast<int>(musicNumber),
        static_cast<int>(mode),
        sceKernelGetCpuId(),
        static_cast<unsigned>(g_commands.size()));
}

void worker_fade_all()
{
    for (u8 i = 0; i < 8; ++i) {
        queue_command(0x02, i);
        queue_command(0x05, i, 0x7f, 0);
    }

    // MAIN 0602B670 stops sequences and resets their volume, not the sound
    // processor/output service. Later cinematic BGM and SFX must remain audible.
    for(unsigned slot=0;slot<g_activeSounds.size();++slot){
        g_activeSounds[slot].volume=0x7f;
        g_activeSounds[slot].stopped=true;
        g_activeSoundIds[slot].store(-1,std::memory_order_release);
        g_activeSoundSequences[slot].store(-1,std::memory_order_release);
    }
}

void worker_pop_sequence(s32 replay)
{
    const auto result=g_sequenceStack.pop();
    if(result!=decltype(g_sequenceStack)::Pop::restore){
        g_loadingFinished.store(g_loadingState<0,std::memory_order_release);
        return;
    }
    const auto saved=g_sequenceStack.entries[g_sequenceStack.index];
    trace_dsp_image("battle-pop-before-restore");
    worker_load_banks(saved.sequence,saved.mode);
    g_resumeSounds=saved.sounds;
    g_resumeAfterLoad=replay!=0 && saved.sequence>=0;
    LAGI_AUDIO_LOG("[BattleAudio] restore sequence=%d depth=%u replay=%d\n",
        saved.sequence,g_sequenceStack.index,int(g_resumeAfterLoad));
}

#include "lagi_e021_audio_worker.inc"
#include "lagi_e022_audio_worker.inc"

void process_audio_events()
{
    AudioEvent event{};
    while (service_morph_fence() && peek_audio_event(event)) {
        if(!morph_before_event(event))break;
        g_audioEventRead.fetch_add(1,std::memory_order_release);
        switch (event.type) {
        case AudioEventType::MorphBegin:
        case AudioEventType::MorphTrigger:
        case AudioEventType::MorphUpdate:
        case AudioEventType::MorphRelease:
        case AudioEventType::MorphRestore:
            execute_morph_event(event);
            break;
        case AudioEventType::CddaPlay: {
            g_cdda.stop();
            lagi::CddaTrack track;
            const bool ready=lagi::disc::audio_track(3,track)&&g_cdda.start(track,true);
            LAGI_AUDIO_LOG("[CDDA] disc=%d track=3 ready=%u start=%llu end=%llu file=%s\n",
                lagi::disc::selected_disc(),unsigned(ready),
                static_cast<unsigned long long>(track.firstByte),
                static_cast<unsigned long long>(track.endByte),track.file.c_str());
            break;
        }
        case AudioEventType::CddaStop:
            g_cdda.fade(static_cast<unsigned>(event.a));
            LAGI_AUDIO_LOG("[CDDA] stop fadeFrames=%d\n",int(event.a));
            break;
        case AudioEventType::LoadBanks:
            worker_load_banks(event.a, event.b);
            break;
        case AudioEventType::StopBanks:
            worker_load_banks(-1, event.b);
            break;
        case AudioEventType::Sound:
            if (g_pendingSounds.size() >= 32)
                g_pendingSounds.erase(g_pendingSounds.begin());
            g_pendingSounds.push_back(
                PendingSound{event.a, event.b, event.c, event.d});
            break;
        case AudioEventType::E021Prepare:
        case AudioEventType::E021StartSound:
        case AudioEventType::E021ExitRamp:
        case AudioEventType::E021Retire:
            execute_e021_audio_event(event);
            break;
        case AudioEventType::E022Prepare:
        case AudioEventType::E022Start:
        case AudioEventType::E022Retire:
            execute_e022_audio_event(event);
            break;
        case AudioEventType::FadeAll:
            worker_fade_all();
            break;
        case AudioEventType::BattleMark:
            trace_dsp_image("battle-mark");
            if constexpr(LAGI_BATTLE_AUDIO_STACK)g_sequenceStack.mark();
            break;
        case AudioEventType::PopSequence:
            if constexpr(LAGI_BATTLE_AUDIO_STACK)worker_pop_sequence(event.a);
            break;
        }
        if(event.type==AudioEventType::E021Prepare || event.type==AudioEventType::E022Prepare ||
           (LAGI_BATTLE_AUDIO_STACK && (event.type==AudioEventType::LoadBanks || event.type==AudioEventType::StopBanks || event.type==AudioEventType::PopSequence)))
            g_pendingSequenceEvents.fetch_sub(1,std::memory_order_release);
    }
}

int audio_worker_thread(SceSize, void*)
{
    g_morphSound={};g_morphDrainPending=false;g_morphPlayerReady=false;
    g_morphAcquiredOwner.store(0,std::memory_order_release);
    if constexpr(LAGI_BATTLE_AUDIO_STACK){
        // A new worker follows sound-RAM bootstrap. Old file identities and
        // sequence pointers must not survive that new memory owner epoch.
        g_bankResidency={};g_sequenceStack={};g_resumeAfterLoad=false;
        std::vector<std::uint8_t> areaMap;
        const bool mapsReady=lagi::disc::read_file("AREAMAP.SND",areaMap) &&
            g_bankResidency.set_area_maps(areaMap.data(),areaMap.size());
        LAGI_AUDIO_LOG("[LagiDSPResidency] mapsReady=%u maps=%u bytes=%u\n",
            unsigned(mapsReady),unsigned(g_bankResidency.areaMaps.size()),unsigned(areaMap.size()));
        g_previousSequence=nullptr;g_stoppedBankMask=0;g_stoppedSlotMask=0;
        g_sequence=nullptr;g_sequenceNumber=-1;g_loadingState=-1;
    }
    g_readySoundSequence.store(-1,std::memory_order_release);
    // COMMON sequence 0 owns persistent system SE plus the initial player/DSP
    // banks. Direct/title startup begins at sequence 75, whose list omits SYS_SE.
    // Restore that boot residency, not a new sequence or replacement mapping.
    g_dspImageOffset=0;g_dspImageBytes=0;g_dspImageLoadedHash=0;
    const bool systemBanksReady = !SoundDataTable.empty() &&
        load_sound_file_list(SoundDataTable.front().m0);
    LAGI_AUDIO_LOG("[AzelAudio] native boot banks ready=%u\n",
        systemBanksReady ? 1u : 0u);
    g_audioWorkerRunning.store(true, std::memory_order_release);
    LAGI_AUDIO_LOG(
        "[AzelAudio:%llu] SCSP worker started cpu=%d targetQueue=%u\n",
        next_audio_trace(),
        sceKernelGetCpuId(),
        kTargetQueuedFrames);

    std::uint64_t iterations = 0, previousEndUs = 0;
    while (!g_audioWorkerStop.load(std::memory_order_acquire)) {
        const bool sample = LAGI_AUDIO_DIAGNOSTICS && (++iterations & 127u) == 0u;
        const auto beginUs = LAGI_AUDIO_DIAGNOSTICS ? sceKernelGetSystemTimeWide() : 0;
        const auto gapUs = previousEndUs ? beginUs - previousEndUs : 0;
        process_audio_events();
        const auto eventsUs = sample ? sceKernelGetSystemTimeWide() : 0;

        service_driver_commands();
        service_pending_sounds();
        service_driver_commands();

        const auto commandsUs = sample ? sceKernelGetSystemTimeWide() : 0;
        lagi_dsp_service_pending(&SCSP.DSP);

        g_cutscenePCM.service();
        service_e021_audio_ack();
        service_e022_audio_ack();
        const auto serviceUs = sample ? sceKernelGetSystemTimeWide() : 0;
        if (!lagi::audio::movieOwnsOutput.load(std::memory_order_acquire) &&
            ((g_gameplayRenderEnabled && g_sequence) || g_cutscenePCM.active() || g_cdda.active())) {
            const auto queueBefore = sample ? lagi::platform::audio::queued_pcm_frames() : 0;
            const auto chunksBefore = g_audioRenderChunks;
            std::uint64_t leaseUs = 0;
            {
                lagi::audio::OutputLease lease;
                if (sample) leaseUs = sceKernelGetSystemTimeWide();
                if (!lagi::audio::movieOwnsOutput.load(std::memory_order_acquire))
                    render_scsp_audio();
            }
            if (sample) {
                const auto endUs = sceKernelGetSystemTimeWide();
                LAGI_AUDIO_LOG(
                    "[AzelAudioWorker] tUs=%llu seq=%d rendered=%u queueBefore=%u queueAfter=%u gapUs=%llu eventsUs=%llu commandsUs=%llu serviceUs=%llu leaseUs=%llu renderAndReleaseUs=%llu totalUs=%llu\n",
                    static_cast<unsigned long long>(endUs),
                    g_sequenceNumber, static_cast<unsigned>(g_audioRenderChunks != chunksBefore),
                    static_cast<unsigned>(queueBefore), static_cast<unsigned>(lagi::platform::audio::queued_pcm_frames()),
                    static_cast<unsigned long long>(gapUs), static_cast<unsigned long long>(eventsUs-beginUs),
                    static_cast<unsigned long long>(commandsUs-eventsUs), static_cast<unsigned long long>(serviceUs-commandsUs),
                    static_cast<unsigned long long>(leaseUs-serviceUs), static_cast<unsigned long long>(endUs-leaseUs),
                    static_cast<unsigned long long>(endUs-beginUs));
            }
            if (lagi::platform::audio::queued_pcm_frames() >=
                kTargetQueuedFrames) {
                sceKernelDelayThread(1000);
            }
        } else if (g_sequence) {
            clock_scsp_discard();
        } else {
            sceKernelDelayThread(1000);
        }
        if constexpr (LAGI_AUDIO_DIAGNOSTICS) previousEndUs = sceKernelGetSystemTimeWide();
    }

    g_cdda.stop();
    g_audioWorkerRunning.store(false, std::memory_order_release);
    return 0;
}

bool start_audio_worker()
{
    if (g_audioWorkerThread >= 0)
        return true;

    g_audioWorkerStop.store(false, std::memory_order_release);
    g_audioWorkerThread = sceKernelCreateThread(
        "LagiSCSPWorker",
        audio_worker_thread,
        0x10000100,
        128u * 1024u,
        0,
        SCE_KERNEL_CPU_MASK_USER_ALL,
        nullptr);
    if (g_audioWorkerThread < 0) {
        LAGI_AUDIO_LOG(
            "[AzelAudio:%llu] SCSP worker create FAILED rc=%d\n",
            next_audio_trace(),
            static_cast<int>(g_audioWorkerThread));
        return false;
    }

    const int startResult =
        sceKernelStartThread(g_audioWorkerThread, 0, nullptr);
    if (startResult < 0) {
        LAGI_AUDIO_LOG(
            "[AzelAudio:%llu] SCSP worker start FAILED rc=%d\n",
            next_audio_trace(),
            startResult);
        sceKernelDeleteThread(g_audioWorkerThread);
        g_audioWorkerThread = -1;
        return false;
    }

    LAGI_AUDIO_LOG(
        "[AzelAudio:%llu] SCSP worker affinity=all-user-cores mask=%08X\n",
        next_audio_trace(), static_cast<unsigned>(SCE_KERNEL_CPU_MASK_USER_ALL));
    return true;
}

void trace_sequence_config(s8 musicNumber, s8 mode)
{
    if constexpr (!LAGI_AUDIO_DIAGNOSTICS) return;
    const int index = static_cast<int>(musicNumber);
    if (index >= 0 &&
        static_cast<std::size_t>(index) < SoundDataTable.size()) {
        const sSequenceConfig& config =
            SoundDataTable[static_cast<std::size_t>(index)];
        LAGI_AUDIO_LOG(
            "[AzelAudio:%llu] BGM loadSoundBanks music=%d mode=%d "
            "areaMap=%d aux=%d mapEntries=%u playerSoundTypes=%u delta=%u flags=%u\n",
            next_audio_trace(), index, static_cast<int>(mode),
            static_cast<int>(config.m8_areaMapIndex),
            static_cast<int>(config.mA),
            static_cast<unsigned>(config.mC_numMapEntries),
            static_cast<unsigned>(config.mD_playerSoundTypes),
            static_cast<unsigned>(config.mE),
            static_cast<unsigned>(config.mF));
    } else {
        LAGI_AUDIO_LOG(
            "[AzelAudio:%llu] BGM loadSoundBanks music=%d mode=%d (stop/invalid sequence)\n",
            next_audio_trace(), index, static_cast<int>(mode));
    }
}

} // namespace

int lagiSubmitCutscenePCM(const void* owner,const std::uint8_t* data,std::size_t bytes,unsigned rate,unsigned channels,unsigned bits,
    const std::uint8_t* wrapped,std::size_t contiguous)
{
    if(!owner || rate<8000 || rate>96000 || (channels!=1&&channels!=2) || (bits!=8&&bits!=16))return -2;
    if(g_cutscenePCMOwner!=owner) {
        g_cutscenePCMOwner=owner;g_cutscenePCMPackets=0;g_cutscenePCM.begin(rate);
        LAGI_AUDIO_LOG("[EPKAudio] start owner=%p rate=%u channels=%u bits=%u\n",owner,rate,channels,bits);
    }
    const auto result=g_cutscenePCM.enqueue(data,bytes,channels,bits,wrapped,contiguous);
    if(result==lagi::StreamedPCM<>::Result::busy)return -1;
    if(result==lagi::StreamedPCM<>::Result::invalid)return -2;
    if(LAGI_AUDIO_DIAGNOSTICS && ++g_cutscenePCMPackets<=2)
        LAGI_AUDIO_LOG("[EPKAudio] packet=%u bytes=%u queuedFrames=%u\n",g_cutscenePCMPackets,unsigned(bytes),g_cutscenePCM.queued());
    return 0;
}
void lagiStopCutscenePCM(const void* owner)
{
    if(g_cutscenePCMOwner!=owner)return;
    LAGI_AUDIO_LOG("[EPKAudio] stop owner=%p packets=%u queuedFrames=%u\n",owner,g_cutscenePCMPackets,g_cutscenePCM.queued());
    g_cutscenePCMOwner=nullptr;g_cutscenePCM.begin(0);
}
void lagiPauseCutscenePCM(const void* owner,bool paused)
{
    if(g_cutscenePCMOwner==owner)g_cutscenePCM.pause(paused);
}
unsigned lagiCutscenePCMQueued(const void* owner)
{
    return g_cutscenePCMOwner==owner ? g_cutscenePCM.queued() : 0u;
}

extern "C" void lagi_audio_stop_worker_for_shutdown() {
    if (g_audioWorkerThread >= 0) {
        g_audioWorkerStop.store(true, std::memory_order_release);
        sceKernelWaitThreadEnd(g_audioWorkerThread, nullptr, nullptr);
        sceKernelDeleteThread(g_audioWorkerThread);
        g_audioWorkerThread=-1;
    }
}

extern "C" void lagiAzelTitleCddaPlay() {
    AudioEvent event{};event.type=AudioEventType::CddaPlay;push_audio_event(event);
}
extern "C" void lagiAzelTitleCddaStop(unsigned fadeFrames) {
    AudioEvent event{};event.type=AudioEventType::CddaStop;
    event.a=static_cast<s32>(std::min(fadeFrames,44100u));push_audio_event(event);
}


extern "C" int m68k_instructionCallback()
{
    return 0;
}

void initSoundDriver()
{
    LAGI_AUDIO_LOG(
        "[AzelAudio:%llu] initSoundDriver -> native 68K/SCSP Vita service\n",
        next_audio_trace());

    lagi::platform::audio::init();
    std::memset(sat_ram, 0, sizeof(sat_ram));

    if (loadFile("SDDRVS.TSK", sat_ram, 0) < 0 ||
        loadFile("AREAMAP.SND", sat_ram + 0x0A000, 0) < 0) {
        LAGI_AUDIO_LOG(
            "[AzelAudio:%llu] SCSP bootstrap files missing\n",
            next_audio_trace());
        return;
    }

    sat_hw_init();
    m68k_write_memory_8(
        0x4E1, m68k_read_memory_8(0x4E1) | 0x80u);

    g_scspInitialized = true;
    reset_active_sounds();
    g_loadingFinished.store(true, std::memory_order_release);

    if (!start_audio_worker()) {
        LAGI_AUDIO_LOG(
            "[AzelAudio:%llu] SCSP worker unavailable\n",
            next_audio_trace());
        return;
    }

    LAGI_AUDIO_LOG(
        "[AzelAudio:%llu] SCSP core initialized cyclesPerSample=%d worker=CPU2\n",
        next_audio_trace(), kM68kCyclesPerSample);
    LAGI_AUDIO_LOG(
        "[AzelAudioPerf] profiler=outer-sampled sampleStride=8 "
        "steadyInterval=256 dspSplit=inner-sampled "
        "slotProfile=sampled no-emulation-changes\n");
}

void updateSoundInterrupt()
{
    // 68K/SCSP ownership lives entirely on LagiSCSPWorker.
}

void updateSound()
{
    // Preserve Azel's frame-level call surface, but never synthesize audio on
    // the game thread. The worker continuously services queued commands and
    // keeps the native PCM ring filled.
    if constexpr (LAGI_AUDIO_DIAGNOSTICS) g_updateSoundCalls.fetch_add(1, std::memory_order_relaxed);
}

void loadSoundBanks(s8 musicNumber, s8 mode)
{
    trace_sequence_config(musicNumber, mode);

    AudioEvent event{};
    event.type = musicNumber < 0
        ? AudioEventType::StopBanks
        : AudioEventType::LoadBanks;
    event.a = static_cast<s32>(musicNumber);
    event.b = static_cast<s32>(mode);
    g_loadingFinished.store(
        musicNumber < 0, std::memory_order_release);
    push_audio_event(event);
}

#include "lagi_e021_audio_producer.inc"
#include "lagi_e022_audio_producer.inc"
#include "lagi_morph_audio_producer.inc"

void playPCM(p_workArea, u32 id)
{
    LAGI_AUDIO_LOG(
        "[AzelAudio:%llu] SFX playPCM task id=%u\n",
        next_audio_trace(), static_cast<unsigned>(id));
    enqueuePlaySoundEffect(static_cast<s32>(id), 1, 0x7f, 0);
}

void lagiAzelFieldPlayPCM(const char* filename)
{
    LAGI_AUDIO_LOG(
        "[AzelAudio:%llu] PCM field file=%s (stream path pending)\n",
        next_audio_trace(), filename ? filename : "<null>");
}

void enqueuePlaySoundEffect(
    s32 soundIndex,
    s32 bankIndex,
    s32 volume,
    s32 arg)
{
    LAGI_AUDIO_LOG(
        "[AzelAudio:%llu] SFX enqueue sound=%d bank=%d volume=%d arg=%d\n",
        next_audio_trace(), static_cast<int>(soundIndex),
        static_cast<int>(bankIndex), static_cast<int>(volume),
        static_cast<int>(arg));

    if (soundIndex < 0)
        return;

    AudioEvent event{};
    event.type = AudioEventType::Sound;
    event.a = soundIndex;
    event.b = bankIndex;
    event.c = volume;
    event.d = arg;
    push_audio_event(event);
}

s32 playBattleSoundEffect(s32 effectIndex)
{
    enqueuePlaySoundEffect(effectIndex, 2, 0, 0);
    return 0;
}

s32 fadeOutAllSequences()
{
    LAGI_AUDIO_LOG(
        "[AzelAudio:%llu] BGM fadeOutAllSequences\n",
        next_audio_trace());

    AudioEvent event{};
    event.type = AudioEventType::FadeAll;
    push_audio_event(event);
    return 0;
}

s32 findSound(s32 soundIndex)
{
    // A pop restores a sequence without a game-thread loadSoundBanks call.
    // Only the worker knows which sequence has actually completed loading.
    const s32 ready = g_readySoundSequence.load(std::memory_order_acquire);
    if(soundIndex<0)return -1;
    if(soundIndex>=100 && (ready<0 ||
        g_pendingSequenceEvents.load(std::memory_order_acquire)!=0 ||
        !g_loadingFinished.load(std::memory_order_acquire)))return -1;
    for (unsigned i = 0; i < g_activeSoundIds.size(); ++i) {
        if (g_activeSoundIds[i].load(std::memory_order_acquire) == soundIndex &&
            (soundIndex < 100 ||
             g_activeSoundSequences[i].load(std::memory_order_acquire) == ready))
            return static_cast<s32>(i);
    }
    return -1;
}

bool isSoundLoadingFinished()
{
    // Observe accepted control events before the completion flag. An older
    // load finishing must not make a newer queued pop appear complete.
    if constexpr(LAGI_BATTLE_AUDIO_STACK)
        if(g_pendingSequenceEvents.load(std::memory_order_acquire)!=0)return false;
    return g_loadingFinished.load(std::memory_order_acquire);
}

void popSoundSequence(s32 param)
{
    LAGI_AUDIO_LOG(
        "[AzelAudio:%llu] BGM popSoundSequence param=%d\n",
        next_audio_trace(), static_cast<int>(param));
    if constexpr(LAGI_BATTLE_AUDIO_STACK){
        AudioEvent event{};event.type=AudioEventType::PopSequence;event.a=param;
        g_loadingFinished.store(false,std::memory_order_release);
        if(!push_audio_event(event))g_loadingFinished.store(true,std::memory_order_release);
    }
}

s32 computePositionalSoundVolume(sVec3_FP* position)
{
    if (!position || g_maxDistance <= 0)
        return 0x7f;

    fixedPoint distSq = MTH_Product3d_FP(*position, *position);
    const s32 distance = static_cast<s32>(sqrt_F(distSq));
    s32 result =
        (static_cast<s32>(g_baseVolume) - 0x7f) *
        distance / g_maxDistance + 0x7f;
    result = std::max<s32>(0, std::min<s32>(0x7f, result));
    return result;
}

void startPositionalSound(s32 soundIndex, sVec3_FP* position)
{
    enqueuePlaySoundEffect(
        soundIndex, 1,
        computePositionalSoundVolume(position), 0);
}

void updatePositionalSound(s32 soundIndex, sVec3_FP* position)
{
    enqueuePlaySoundEffect(
        soundIndex, 5,
        computePositionalSoundVolume(position), 0);
}

void setSoundDistanceParams(s32 maxDistance, s16 baseVolume)
{
    g_maxDistance = maxDistance;
    g_baseVolume = baseVolume;
}

void battleLoading_InitSub0()
{
    if constexpr(LAGI_BATTLE_AUDIO_STACK){
        AudioEvent event{};event.type=AudioEventType::BattleMark;
        push_audio_event(event);
    }
}
