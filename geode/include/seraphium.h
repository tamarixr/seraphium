#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SfFrameStats {
    uint64_t samples;
    uint64_t total_samples;
    uint64_t mean_interval_ns;
    uint64_t p99_interval_ns;
    uint64_t p999_interval_ns;
    uint64_t mean_draw_ns;
} SfFrameStats;

enum SfRecordingStatus {
    SF_RECORDING_ACTIVE = 0,
    SF_RECORDING_UNSUPPORTED = 1,
    SF_RECORDING_DISABLED = 2,
    SF_RECORDING_SAFE_MODE = 3,
    SF_RECORDING_NOT_REQUESTED = 4,
    SF_RECORDING_QUARANTINED = 5
};

uint8_t sf_initialize(uint8_t supported, uint8_t enabled, uint8_t safe_mode, uint8_t record);
uint8_t sf_is_active(void);
uint8_t sf_recording_status(void);
uint64_t sf_dropped_samples(void);
uint64_t sf_session(void);
void sf_disable(void);
uint8_t sf_record_frame(uint64_t interval_ns, uint64_t draw_ns);
SfFrameStats sf_frame_stats(void);
SfFrameStats sf_record_frame_report(uint64_t session, uint64_t interval_ns, uint64_t draw_ns);

typedef struct SfMenuFrame {
    uint32_t flags;
    uint32_t preferences;
    uint32_t changed;
    uint32_t batches;
} SfMenuFrame;
typedef struct SfMenuError { uint8_t bytes[256]; } SfMenuError;
void sf_menu_configure(uint8_t supported, uint8_t forced_safe, uint8_t enabled, uint8_t safe_mode, uint8_t record, uint8_t ascii_text, uint8_t geometry_streaming, uint8_t sprite_renderer, uint8_t trigger_remaps);
uint8_t sf_menu_is_open(void);
uint8_t sf_menu_toggle(void);
uint8_t sf_menu_event(uint32_t kind, float x, float y);
SfMenuFrame sf_menu_frame(int32_t width, int32_t height, float scale);
SfMenuError sf_menu_error(void);
void sf_menu_release(void);

uint8_t sf_ascii_widen(const uint8_t* input, uint32_t length, uint16_t* output, uint32_t capacity);
uint8_t sf_ascii_check(const uint8_t* input, uint32_t length);
#ifdef _WIN32
#define SF_GL_CALL __stdcall
#else
#define SF_GL_CALL
#endif
typedef void* (SF_GL_CALL *SfMapRange)(uint32_t, intptr_t, intptr_t, uint32_t);
typedef uint8_t (SF_GL_CALL *SfUnmap)(uint32_t);
uint8_t sf_stream_upload(const uint8_t* input, uint64_t offset, uint64_t bytes, SfMapRange map, SfUnmap unmap);
uint8_t sf_stream_replace(const uint8_t* input, uint64_t bytes, SfMapRange map, SfUnmap unmap);
#undef SF_GL_CALL

typedef struct SfAtlasDraw {
    const uint8_t* vertices;
    uint64_t capacity_bytes;
    uint64_t resource_id;
    uint32_t vertex_buffer, index_buffer, count, start;
    uint8_t dirty;
    uint8_t reserved[7];
} SfAtlasDraw;
uint8_t sf_game_renderer_ready(void);
uint8_t sf_game_draw_atlas(const SfAtlasDraw* draw);
uint8_t sf_game_draw_sprite(const uint8_t* quad);
void sf_game_forget_atlas(uint64_t id);
void sf_game_renderer_release(void);
#ifdef __cplusplus
}
#endif
