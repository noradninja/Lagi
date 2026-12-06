// Included inside the native audio TU's anonymous namespace after the worker
// bank/sound services. The event ring remains single producer/single consumer.
using E021Phase=lagi::E021AudioPhase;
lagi::E021AudioFence g_e021AudioFence;
AudioEvent g_e021PendingAck{}; // worker only, generation zero means none
E021Phase e021PendingPhase(AudioEventType type){
    switch(type){
    case AudioEventType::E021Prepare:return E021Phase::Preparing;
    case AudioEventType::E021StartSound:return E021Phase::Starting;
    case AudioEventType::E021ExitRamp:return E021Phase::Ramping;
    case AudioEventType::E021Retire:return E021Phase::Retiring;
    default:return E021Phase::Idle;
    }
}
void execute_e021_audio_event(const AudioEvent& event){
    const auto pending=e021PendingPhase(event.type);
    if(!event.generation||pending==E021Phase::Idle||g_e021PendingAck.generation||
        g_e021AudioFence.state(event.generation)!=pending)return;
    bool ok=true;
    switch(event.type){
    case AudioEventType::E021Prepare:
        lagi::prepareE021AudioBanks(g_sequenceNumber,[](int seq,int mode){worker_load_banks(seq,mode);});
        break;
    case AudioEventType::E021StartSound:
    case AudioEventType::E021ExitRamp:
        ok=g_sequenceNumber==0x0a&&g_loadingState<0&&g_scspInitialized&&
            g_readySoundSequence.load(std::memory_order_acquire)==0x0a;
        if(ok){
            service_pending_sounds();
            if(event.type==AudioEventType::E021StartSound)
                ok=lagi::startE021AudioSound(true,[](int id){return find_active_sound(id);},
                    [](int id,int bank,int volume,int arg){submit_sound_request(PendingSound{id,bank,volume,arg});});
            else ok=lagi::emitE021ExitRamp(event.a,[](int type,int slot,int target,int duration){
                queue_command(static_cast<u8>(type),static_cast<u8>(slot),static_cast<u8>(target),static_cast<u8>(duration));
            });
        }
        break;
    case AudioEventType::E021Retire:break; // FIFO fence, no invented stop/fade
    default:return;
    }
    if(!ok){g_e021AudioFence.acknowledge(event.generation,pending,false);return;}
    g_e021PendingAck=event;
}
// Only the SCSP worker calls this, after driver service and PCM generation
// service. The mailbox must be acknowledged, not merely written to.
void service_e021_audio_ack(){
    if(!g_e021PendingAck.generation)return;
    const auto event=g_e021PendingAck;
    const auto pending=e021PendingPhase(event.type);
    if(g_e021AudioFence.state(event.generation)!=pending){g_e021PendingAck={};return;}
    if(pending!=E021Phase::Retiring&&g_loadingState<0&&
        (!g_scspInitialized||g_sequenceNumber!=0x0a||g_readySoundSequence.load(std::memory_order_acquire)!=0x0a||
         (pending==E021Phase::Starting&&find_active_sound(100)<0))){
        g_e021AudioFence.acknowledge(event.generation,pending,false);g_e021PendingAck={};return;
    }
    if(!g_scspInitialized||!lagi::e021AudioDrainReady(true,g_loadingState,g_commands.empty(),g_pendingSounds.empty(),m68k_read_memory_8(0x4e0)))return;
    if(pending==E021Phase::Retiring&&g_cutscenePCM.active())return;
    // Clear the worker-local pending slot before publishing the ack; the next
    // producer event can then be admitted immediately without being dropped.
    g_e021PendingAck={};
    g_e021AudioFence.acknowledge(event.generation,pending,true);
}
