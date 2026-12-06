#pragma once
#include <cstddef>
#include <cstdint>
struct s_workArea;
struct s_task;
struct s_3dModel;
struct sStreamingFile;
struct LagiE021StreamActor {
    sStreamingFile* stream{};
    s_workArea* owner{};
    s_task* task{};
    s_3dModel* model{};
    const std::uint8_t* bytes{};
    std::size_t modelBytes{},textureBytes{};
    unsigned textureUnits{},entity{};
    std::uint64_t serial{};
};
// Typed publication at the EPK default-actor construction boundary. Only
// E021 entities0/1 are admitted. No guesses about a work area's C++ layout.
bool lagiPublishE021StreamActor(sStreamingFile* stream,unsigned entity,s_workArea* owner,
    s_3dModel* model,const std::uint8_t* bytes,std::size_t modelBytes,std::size_t textureBytes,unsigned textureUnits);
void lagiForgetE021StreamActor(s_workArea* owner);
bool lagiQueryE021StreamActor(unsigned entity,LagiE021StreamActor& out);
bool lagiClaimE021StreamDraw(const LagiE021StreamActor& actor,s_workArea* child);
void lagiReleaseE021StreamDraw(const LagiE021StreamActor& actor,s_workArea* child);
bool lagiE021StreamDrawClaimed(s_workArea* owner);
