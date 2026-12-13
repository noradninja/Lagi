// Game-thread interface. Only the SPSC event producer and atomic cancellation
// watermark are touched here. Never read SCSP or worker-owned mixer state.
static void cancel_morph_owner(std::uint32_t owner)
{
    const auto old=g_morphCancelledThrough.load(std::memory_order_relaxed);
    if(owner>old)g_morphCancelledThrough.store(owner,std::memory_order_release);
}

static bool queue_morph_event(AudioEventType type,std::uint32_t owner,int x=0,int y=0)
{
    if(!owner)return false;
    AudioEvent event{};event.type=type;event.generation=owner;event.a=x;event.b=y;
    if(g_audioWorkerRunning.load(std::memory_order_acquire) && push_audio_event(event))return true;
    if(type!=AudioEventType::MorphUpdate){
        // A failed lifecycle event must not strand a note or a volume lease.
        // Generations are monotonic, nonwrapping and issued by one producer.
        cancel_morph_owner(owner);
    }
    return false;
}

std::uint32_t lagiBeginMorphSound()
{
    static std::uint32_t generation=0;
    if(generation==UINT32_MAX)return 0;
    const auto owner=++generation;
    return queue_morph_event(AudioEventType::MorphBegin,owner)?owner:0;
}
void lagiTriggerMorphSound(std::uint32_t owner,int x,int y)
{ queue_morph_event(AudioEventType::MorphTrigger,owner,x,y); }
void lagiUpdateMorphSound(std::uint32_t owner,int x,int y)
{ queue_morph_event(AudioEventType::MorphUpdate,owner,x,y); }
void lagiReleaseMorphSound(std::uint32_t owner)
{
    // A submenu closed while its begin is waiting for bank readiness must
    // not hold later scene events behind a now-unwanted acquisition.
    if(owner && g_morphAcquiredOwner.load(std::memory_order_acquire)!=owner){
        cancel_morph_owner(owner);
        return;
    }
    queue_morph_event(AudioEventType::MorphRelease,owner);
}
void lagiRestoreMorphSound(std::uint32_t owner)
{ queue_morph_event(AudioEventType::MorphRestore,owner); }
