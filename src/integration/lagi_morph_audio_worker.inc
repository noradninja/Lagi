// Included inside the audio worker's implementation namespace, after
// service_pending_sounds. All driver state below is worker-owned.
lagi::MorphSoundTransaction g_morphSound;
bool g_morphDrainPending=false;

void emit_morph_packet(lagi::MorphSoundPacket p)
{
    queue_command(p.type,p.p1,p.p2,p.p3,p.p4);
}

bool morph_driver_idle()
{
    // SDDRVS.TSK v2.08: 10C2/10C6 compare MIDI FIFO read/write bytes
    // at A6+1842/+1840 (A6=7000), before dispatching mailbox commands.
    // Mailbox acknowledgement alone does not prove MIDI delivery.
    return g_scspInitialized && g_loadingState<0 && g_commands.empty() &&
        !(m68k_read_memory_8(0x4E0)&0x80u) &&
        m68k_read_memory_8(0x8840)==m68k_read_memory_8(0x8842);
}

void morph_restore_bookkeeping()
{
    // MAIN 0601B420..0601B448 resets all eight logical volume entries.
    for(auto& sound:g_activeSounds)sound.volume=0x80;
    g_morphAcquiredOwner.store(0,std::memory_order_release);
    g_morphDrainPending=true;
}

void abort_morph_sound()
{
    const auto owner=g_morphSound.owner();
    if(g_morphSound.abort(emit_morph_packet)){
        morph_restore_bookkeeping();
        lagi::platform::logging::writef("[MorphAudio] owner=%u abort seq=%d\n",unsigned(owner),int(g_sequenceNumber));
    }
}

bool is_morph_event(AudioEventType type)
{
    switch(type){
    case AudioEventType::MorphBegin: case AudioEventType::MorphTrigger:
    case AudioEventType::MorphUpdate: case AudioEventType::MorphRelease:
    case AudioEventType::MorphRestore: return true;
    default: return false;
    }
}

bool morph_event_cancelled(const AudioEvent& event)
{
    return is_morph_event(event.type) && (!event.generation ||
        event.generation<=g_morphCancelledThrough.load(std::memory_order_acquire));
}

bool service_morph_fence()
{
    const auto owner=g_morphSound.owner();
    if(owner && owner<=g_morphCancelledThrough.load(std::memory_order_acquire))
        abort_morph_sound();
    if(g_morphDrainPending){
        if(!morph_driver_idle())return false;
        g_morphDrainPending=false;
        lagi::platform::logging::writef("[MorphAudio] retire drain complete seq=%d\n",int(g_sequenceNumber));
    }
    return true;
}

bool morph_before_event(const AudioEvent& event)
{
    if(morph_event_cancelled(event))return true;
    if(event.type==AudioEventType::MorphBegin){
        if(g_morphSound.owner()){
            abort_morph_sound();
            return false;
        }
        // Do not acquire against the previous scene's bank while loading.
        if(g_sequence && g_loadingState>=0)return false;
        service_pending_sounds(); // older logical SFX precede raw acquisition
        return true;
    }
    if(is_morph_event(event.type)){
        if(event.type==AudioEventType::MorphTrigger &&
            event.generation==g_morphSound.owner() &&
            g_morphSound.phase()==lagi::MorphSoundTransaction::Phase::Primed)
            return morph_driver_idle(); // program setup must reach the driver first
        return true;
    }
    if(!g_morphSound.owner())return true;
    // All bank/fade/stack/cinematic ownership changes must wait for retirement.
    // Ordinary logical SFX may continue unless they replace control group 4.
    bool conflicts=event.type!=AudioEventType::Sound &&
        event.type!=AudioEventType::CddaPlay && event.type!=AudioEventType::CddaStop;
    if(event.type==AudioEventType::Sound && event.b==1 && event.a>=0 && event.a<=32767){
        const auto config=sound_config_for(static_cast<s16>(event.a));
        conflicts=!config.isNull() && readSaturnS8(config+3)==4;
    }
    if(conflicts){
        abort_morph_sound();
        return false;
    }
    return true;
}

void execute_morph_event(const AudioEvent& event)
{
    if(morph_event_cancelled(event))return;
    const auto owner=event.generation;
    switch(event.type){
    case AudioEventType::MorphBegin: {
        if(!g_sequence || g_loadingState>=0 || !g_morphPlayerReady || !g_scspInitialized){
            lagi::platform::logging::writef("[MorphAudio] owner=%u unavailable seq=%d bank=%u\n",unsigned(owner),int(g_sequenceNumber),unsigned(g_morphPlayerReady));
            break;
        }
        lagi::MorphSoundVolumes volumes{};
        for(unsigned i=0;i<volumes.size();++i)volumes[i]=g_activeSounds[i].volume;
        if(g_morphSound.begin(owner,volumes,emit_morph_packet)){
            // A raw start replaces physical control 4; it is not a logical
            // sound ID and must never be replayed by the battle audio stack.
            g_activeSounds[4].soundIndex=-1;
            g_activeSounds[4].stopped=true;
            g_activeSoundIds[4].store(-1,std::memory_order_release);
            g_activeSoundSequences[4].store(-1,std::memory_order_release);
            g_morphAcquiredOwner.store(owner,std::memory_order_release);
            lagi::platform::logging::writef("[MorphAudio] owner=%u begin seq=%d\n",unsigned(owner),int(g_sequenceNumber));
        }
        break;
    }
    case AudioEventType::MorphTrigger:
        if(g_morphSound.trigger(owner,event.a,event.b,emit_morph_packet))
            lagi::platform::logging::writef("[MorphAudio] owner=%u trigger\n",unsigned(owner));
        break;
    case AudioEventType::MorphUpdate:
        // Cursor controls repeat on every native draw. Only noncritical
        // modulation may be skipped under mailbox pressure, never note-off.
        if(g_commands.size()<=16)g_morphSound.update(owner,event.a,event.b,emit_morph_packet);
        break;
    case AudioEventType::MorphRelease:
        if(g_morphSound.release(owner,emit_morph_packet))
            lagi::platform::logging::writef("[MorphAudio] owner=%u release\n",unsigned(owner));
        break;
    case AudioEventType::MorphRestore:
        if(g_morphSound.restore(owner,emit_morph_packet)){
            morph_restore_bookkeeping();
            lagi::platform::logging::writef("[MorphAudio] owner=%u restore\n",unsigned(owner));
        }
        break;
    default: break;
    }
}
