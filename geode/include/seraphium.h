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

#ifdef __cplusplus
}
#endif
