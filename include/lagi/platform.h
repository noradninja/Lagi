#pragma once
#include "lagi/scene_nbg0.h"
#include <cstddef>
#include <cstdint>
#include "lagi/lagi_menu_nbg2.h"
#include "lagi/vdp2_sprite_color.h"
#include "lagi/rbg_coefficient_address.h"
#include "lagi/native_vdp1_publication.h"
#include "lagi/native_vdp1_retention.h"

namespace lagi::azel { struct StaticRoomDebugMesh; struct BasicWingDebugMesh; }
namespace lagi::platform {
bool init(); void shutdown(); bool running(); void begin_frame(); void end_frame();
namespace input { int launcher_stick_direction(); bool init(); void update(); bool exit_requested(); unsigned short saturn_buttons_down(); unsigned short saturn_buttons_pressed(); float analog_x(); float analog_y(); float analog_zoom(); float analog_camera_x(); float analog_camera_y(); int digital_x(); int digital_y(); bool run_held(); bool camera_held(); bool reset_scene_pressed(); bool prev_mode_pressed(); bool next_mode_pressed(); }
namespace filesystem { bool init(); const char* data_root(); bool game_data_present(); }
namespace logging { bool init(); void shutdown(); void writef(const char* format, ...); const char* path(); bool ready(); int last_error(); }
namespace renderer { void launcher_present(const bool available[4], int selected); void launcher_fade(int frame, int frames); bool init(); void shutdown(); void begin_frame(); void end_frame(); void set_fov(float degrees); void invalidate_cram_range(unsigned int start, unsigned int size); void invalidate_vdp1_texture_range(unsigned int start, unsigned int size); void set_azel_alive(bool alive); void set_disc_alive(bool alive); void status(const char* text, unsigned int color); void failure(const char* text); void show_game_presentation(); void toggle_debug_console(); void toggle_full_debug_screen(); bool debug_console_visible(); bool load_basic_wing_viewer(); bool load_edge_idle_model(lagi::azel::BasicWingDebugMesh&& mesh); bool load_edge_shadow_model(lagi::azel::BasicWingDebugMesh&& mesh); bool load_static_room_viewer(const lagi::azel::StaticRoomDebugMesh& mesh); bool presentation_active(); void presentation_profile_tasks_us(unsigned int microseconds); void presentation_wait_frame_slot(); void presentation_publish_frame(); void presentation_set_scene_color_offset(int red, int green, int blue); void presentation_camera_update(); void presentation_set_scene_mode(unsigned int gameMode); void presentation_set_field_scene_key(unsigned int key); void presentation_set_clip_planes(float nearPlane, float farPlane); void presentation_set_native_view_matrix(const std::int32_t matrix[12]); unsigned presentation_player_animation_frames(unsigned animation); void presentation_set_player(float x, float y, float z, float yaw, bool grounded, unsigned contacts, unsigned animation, unsigned frame, unsigned previousAnimation, unsigned previousFrame, float transition); void presentation_set_camera(const float position[3], const float rawPosition[3], const float target[3], const float up[3], float yaw, float pitch, float distance); void presentation_set_vdp2_text(const unsigned char* vram, const unsigned char* cram, const unsigned char* lineScroll, unsigned int menuId, bool saveLayout, int nbg0ScrollX, int nbg0ScrollY, int nbg1ScrollX, int nbg1ScrollY, int nbg3ScrollX, int nbg3ScrollY, unsigned incrementalScope=0, std::uint32_t producerFrame=0); bool movie_present_frame(const std::uint32_t* rgba, unsigned int width, unsigned int height, unsigned int pitchPixels); bool movie_present_cinepak_payload(const std::uint32_t* payload, unsigned int payloadWidth, unsigned int payloadHeight, unsigned int sourceWidth, unsigned int sourceHeight); bool movie_republish_frame(); bool frontend_present_vdp2(const unsigned char* vram, const unsigned char* cram, unsigned int layout, int scrollX, int scrollY, unsigned int flags, unsigned int tvmd);
// NBG2 state is captured only after its associated text/VRAM snapshot.
void presentation_set_menu_nbg2(const lagi::MenuNbg2State& state);
void presentation_set_scene_nbg0(const lagi::SceneNbg0State& state);
void presentation_profile_field_phase(bool sceneTransition, bool battleCover,
    bool fieldPaused, bool fadeActive);
void presentation_set_sprite_color_state(const lagi::Vdp2SpriteColorState& state);
void presentation_set_native_vdp1_control(lagi::NativeVdp1Control control);
lagi::NativeVdp1RetentionReceipt presentation_wait_vdp1_retention_receipt(lagi::NativeVdp1Control control);
// Native scene cadence; title and Cinepak retain their separate schedulers.
void presentation_set_native_frame_vblanks(unsigned int count);
#if LAGI_GROUND_PROJECTION_TRACE
// Diagnostic-only projection inputs, staged with the native publication.
void presentation_set_ground_projection_trace(int widthPx,int heightPx,std::uint32_t producerFrame);
#endif
struct FrontendRbg0State {
    std::uint16_t ramctl=0;
    std::uint16_t backColor=0;
    std::uint32_t planeA[16];
    std::uint32_t planeB[16];
    std::uint32_t rpmd;
    std::uint32_t plsz;
    std::uint32_t plszB;
    std::uint32_t screenOverA;
    std::uint32_t screenOverB;
    std::uint32_t overPatternA;
    std::uint32_t overPatternB;
    std::uint32_t bgon;
    std::uint32_t chctlb;
    std::uint32_t pncr;
    std::uint32_t craofb;
    std::uint32_t ktctl;
    std::uint32_t ktaof;
    std::uint32_t wctlc;
    std::uint32_t wctld;
    std::int32_t window0[4];
    std::int32_t window1[4];
    std::uint32_t lineWindow0Address;
    std::uint32_t lineWindow1Address;
    std::uint32_t lineWindowMask;

    // Renderer-ready rotation coefficients for parameter A/B. These are
    // derived once per Azel frame from Saturn 16.16 rotation state so the
    // SGX fragment program only performs per-pixel coefficient lookup and
    // tile sampling.
    // transform: {Xbase,Ybase,dX,dY, XyStep,YyStep,Xp,Yp}
    // coefficient: {KAst,dKAst,dKAx,unused}
    float transformA[8]{};
    float transformB[8]{};
    float coefficientA[4]{};
    float coefficientB[4]{};
    // Exact producer words belong to the same published frame as the floats.
    lagi::RbgFixedCoefficient fixedCoefficientA{}, fixedCoefficientB{};
};
void frontend_set_rbg0_state(const FrontendRbg0State& state);
#if LAGI_VDP2_STAGING_TRACE
// Producer-only counters; no publication ownership or GPU waits.
void presentation_vdp2_staging_trace_begin(bool active);
void presentation_vdp2_staging_trace_report(std::uint64_t frame,std::uint64_t request);
#endif
void presentation_set_vdp2_background(const FrontendRbg0State& state,
    const unsigned char* vram, const unsigned char* cram, bool enabled,
    unsigned int incrementalScope=0, std::uint32_t producerFrame=0);
void set_azel_color_offset_state(
    unsigned int enableMask,
    unsigned int selectMask,
    int aRed, int aGreen, int aBlue,
    int bRed, int bGreen, int bBlue); void movie_clear_frame(); }
namespace frontend_music {
void start();
void stop();
void play_navigation();
void play_confirm();
}
namespace audio {
bool init();
void shutdown();
void update();
bool start_pcm_stream(unsigned int sampleRate, unsigned int channels);
std::size_t write_pcm_frames(const std::int16_t* interleaved, std::size_t frames);
void finish_pcm_stream();
void stop_pcm_stream();
std::uint64_t played_pcm_frames();
std::size_t queued_pcm_frames();
bool pcm_stream_drained();
bool pcm_stream_active();
}
}
