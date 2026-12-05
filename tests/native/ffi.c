#include "seraphium.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(value) do { if (!(value)) { fprintf(stderr, "check failed at line %d\n", __LINE__); abort(); } } while (0)
_Static_assert(sizeof(SfFrameStats) == 48, "C ABI size");
_Static_assert(offsetof(SfFrameStats, mean_draw_ns) == 40, "C ABI field offset");

int main(void) {
    CHECK(sf_initialize(0, 1, 0, 1) == 0);
    CHECK(sf_recording_status() == SF_RECORDING_UNSUPPORTED);
    CHECK(sf_initialize(1, 1, 1, 1) == 0);
    CHECK(sf_recording_status() == SF_RECORDING_SAFE_MODE);
    CHECK(sf_initialize(1, 1, 0, 1) == 1);
    uint64_t session = sf_session();
    CHECK((session & 1) == 1);
    CHECK(sf_record_frame_report(session, 0, 5).samples == 0);
    for (int i = 1; i <= 300; ++i) {
        SfFrameStats report = sf_record_frame_report(session, 4000000, 2000000);
        CHECK(report.samples == (i == 300 ? 300 : 0));
    }
    SfFrameStats stats = sf_frame_stats();
    CHECK(stats.samples == 300 && stats.total_samples == 300);
    CHECK(stats.mean_interval_ns == 4000000 && stats.p99_interval_ns == 4000000);
    CHECK(stats.p999_interval_ns == 4000000 && stats.mean_draw_ns == 2000000);
    CHECK(sf_dropped_samples() == 0);
    sf_disable();
    CHECK(sf_is_active() == 0 && sf_recording_status() == SF_RECORDING_DISABLED);
    CHECK(sf_record_frame_report(session, 1000000000, 100).samples == 0);
    CHECK(sf_initialize(1, 1, 0, 1) == 1);
    CHECK(sf_session() != session);
    CHECK(sf_record_frame_report(session, 1000000000, 100).samples == 0);
    CHECK(sf_frame_stats().samples == 0);
    for (int i = 1; i <= 300; ++i) CHECK(sf_record_frame(10, 5) == (i == 300));
    CHECK(sf_frame_stats().mean_interval_ns == 10);
    CHECK(sizeof(SfMenuFrame) == 16 && sizeof(SfMenuError) == 256);
    sf_menu_configure(0,0,1,0,0,1,1,0,0);
    CHECK(sf_menu_toggle() == 0);
    sf_menu_configure(1,1,1,0,0,1,1,0,0);
    CHECK(sf_menu_toggle() == 0);
    sf_menu_configure(1,0,1,0,0,1,1,0,0);
    CHECK(sf_menu_toggle() == 1);
    CHECK(sf_menu_event(1,0,0) == 1);
    CHECK(sf_menu_event(3,0,0) == 1);
    sf_menu_configure(1,0,1,1,0,1,1,0,0);
    CHECK(sf_menu_is_open() == 0);
    SfMenuFrame menu = sf_menu_frame(0,0,1);
    CHECK(menu.changed == 2 && (menu.preferences & 2) != 0 && menu.batches == 0);
    CHECK(sf_menu_toggle() == 0);
    sf_menu_release();
    puts("C/Rust ABI and lifecycle passed");
    return 0;
}
