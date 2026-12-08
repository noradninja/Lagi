// Same worker and event FIFO as E021, separate scene generation namespace.
lagi::E021AudioFence g_e022AudioFence;
AudioEvent g_e022PendingAck{};
E021Phase e022PendingPhase(AudioEventType type){
    switch(type){
    case AudioEventType::E022Prepare:return E021Phase::Preparing;
    case AudioEventType::E022Start:return E021Phase::Starting;
    case AudioEventType::E022Retire:return E021Phase::Retiring;
    default:return E021Phase::Idle;
    }
}
bool e022BankReady(){return g_loadingState<0&&g_scspInitialized&&g_sequenceNumber==0x45&&g_readySoundSequence.load(std::memory_order_acquire)==0x45;}
void execute_e022_audio_event(const AudioEvent& event){
    const auto pending=e022PendingPhase(event.type);
    if(!event.generation||pending==E021Phase::Idle||g_e022AudioFence.state(event.generation)!=pending)return;
    if(g_e022PendingAck.generation||g_e021PendingAck.generation){g_e022AudioFence.acknowledge(event.generation,pending,false);return;}
    if(pending==E021Phase::Preparing){worker_load_banks(-1,0);worker_load_banks(0x45,0);}
    else if(pending==E021Phase::Starting){
        if(!e022BankReady()){g_e022AudioFence.acknowledge(event.generation,pending,false);return;}
        service_pending_sounds();
        submit_sound_request(PendingSound{100,1,127,0});
    }
    // Retire is a FIFO/drain fence, not an additional authored stop command.
    g_e022PendingAck=event;
}
void service_e022_audio_ack(){
    if(!g_e022PendingAck.generation)return;
    const auto event=g_e022PendingAck;
    const auto pending=e022PendingPhase(event.type);
    if(g_e022AudioFence.state(event.generation)!=pending){g_e022PendingAck={};return;}
    if(pending!=E021Phase::Retiring&&g_loadingState<0&&(!e022BankReady()||(pending==E021Phase::Starting&&find_active_sound(100)<0))){
        g_e022PendingAck={};g_e022AudioFence.acknowledge(event.generation,pending,false);return;
    }
    if(!lagi::e021AudioDrainReady(g_scspInitialized,g_loadingState,g_commands.empty(),g_pendingSounds.empty(),m68k_read_memory_8(0x4e0)))return;
    if(pending==E021Phase::Retiring&&g_cutscenePCM.active())return;
    g_e022PendingAck={};g_e022AudioFence.acknowledge(event.generation,pending,true);
}
