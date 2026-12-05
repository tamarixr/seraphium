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

uint8_t sf_initialize(uint8_t supported, uint8_t enabled, uint8_t safe_mode, uint8_t record);
uint8_t sf_is_active(void);
void sf_disable(void);
uint8_t sf_record_frame(uint64_t interval_ns, uint64_t draw_ns);
SfFrameStats sf_frame_stats(void);

#ifdef __cplusplus
}
#endif
