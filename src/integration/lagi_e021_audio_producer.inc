// Game-thread APIs. No worker state or mailbox reads on this side.
static std::uint32_t e021Generation(std::uint64_t generation){
    return generation<=lagi::E021AudioFence::maxGeneration?static_cast<std::uint32_t>(generation):0;
}
bool lagiQueueE021PrepareAudio(std::uint64_t generation){
    const auto g=e021Generation(generation);
    if(!g_audioWorkerRunning.load(std::memory_order_acquire)||!g_e021AudioFence.begin(g))return false;
    AudioEvent event{};event.type=AudioEventType::E021Prepare;event.generation=g;
    if(push_audio_event(event))return true;
    // Nothing entered the queue. Latch failure, not a successful worker ack.
    g_e021AudioFence.acknowledge(g,E021Phase::Preparing,false);return false;
}
lagi::E021AudioPhase lagiE021AudioPhase(std::uint64_t generation){
    return g_e021AudioFence.state(e021Generation(generation));
}
bool lagiE021AudioWorkerAvailable(){return g_audioWorkerRunning.load(std::memory_order_acquire);}
bool lagiQueueE021StartSound(std::uint64_t generation){
    const auto g=e021Generation(generation);
    if(!lagiE021AudioWorkerAvailable())return false;
    return g_e021AudioFence.request(g,E021Phase::Ready,E021Phase::Starting,[&]{
        AudioEvent event{};event.type=AudioEventType::E021StartSound;event.generation=g;return push_audio_event(event);
    });
}
bool lagiQueueE021ExitRamp(std::uint64_t generation,int duration){
    const auto g=e021Generation(generation);
    if(duration!=2||!lagiE021AudioWorkerAvailable())return false;
    return g_e021AudioFence.request(g,E021Phase::Started,E021Phase::Ramping,[&]{
        AudioEvent event{};event.type=AudioEventType::E021ExitRamp;event.a=duration;event.generation=g;return push_audio_event(event);
    });
}
bool lagiQueueE021RetireAudio(std::uint64_t generation,bool completed){
    const auto g=e021Generation(generation);
    if(!lagiE021AudioWorkerAvailable())return false;
    const auto phase=g_e021AudioFence.state(g);
    if(completed&&phase!=E021Phase::Ramped)return false;
    return g_e021AudioFence.request(g,phase,E021Phase::Retiring,[&]{
        AudioEvent event{};event.type=AudioEventType::E021Retire;event.generation=g;return push_audio_event(event);
    });
}
