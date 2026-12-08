bool lagiQueueE022PrepareAudio(std::uint32_t generation){
    if(!lagiE021AudioWorkerAvailable()||!g_e022AudioFence.begin(generation))return false;
    AudioEvent event{};event.type=AudioEventType::E022Prepare;event.generation=generation;
    if(push_audio_event(event))return true;
    g_e022AudioFence.acknowledge(generation,E021Phase::Preparing,false);return false;
}
lagi::E021AudioPhase lagiE022AudioPhase(std::uint32_t generation){return g_e022AudioFence.state(generation);}
bool lagiQueueE022StartAudio(std::uint32_t generation){
    if(!lagiE021AudioWorkerAvailable())return false;
    return g_e022AudioFence.request(generation,E021Phase::Ready,E021Phase::Starting,[&]{
        AudioEvent event{};event.type=AudioEventType::E022Start;event.generation=generation;return push_audio_event(event);
    });
}
bool lagiQueueE022RetireAudio(std::uint32_t generation,bool completed){
    if(!lagiE021AudioWorkerAvailable())return false;
    const auto phase=g_e022AudioFence.state(generation);
    if(completed&&phase!=E021Phase::Started)return false;
    return g_e022AudioFence.request(generation,phase,E021Phase::Retiring,[&]{
        AudioEvent event{};event.type=AudioEventType::E022Retire;event.generation=generation;return push_audio_event(event);
    });
}
