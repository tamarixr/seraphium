#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <chrono>
#include <cstdlib>
#include <string_view>
#include <windows.h>
#include "seraphium.h"

using namespace geode::prelude;
using Clock = std::chrono::steady_clock;

static_assert(sizeof(SfFrameStats) == 48);

static uint64_t ns(Clock::duration duration) noexcept {
    auto count = std::chrono::duration_cast<std::chrono::nanoseconds>(duration).count();
    return count > 0 ? static_cast<uint64_t>(count) : 0;
}

$on_mod(Loaded) {
    auto* mod = Mod::get();
    const auto version = Loader::get()->getGameVersion();
    const auto* safeEnv = std::getenv("SERAPHIUM_SAFE_MODE");
    const bool safeMode = mod->getSettingValue<bool>("safe-mode")
        || (safeEnv && std::string_view(safeEnv) == "1");
    const bool active = sf_initialize(
        version == "2.2091",
        mod->getSettingValue<bool>("enabled"),
        safeMode,
        mod->getSettingValue<bool>("frame-recording")
    ) != 0;

    SYSTEM_INFO system{};
    GetSystemInfo(&system);
    MEMORYSTATUSEX memory{};
    memory.dwLength = sizeof(memory);
    const auto ramMiB = GlobalMemoryStatusEx(&memory) ? memory.ullTotalPhys / 1048576 : 0;
    log::info("Seraphium alpha: GD {}, recording {}, logical CPUs {}, RAM MiB {}, mods enumerated {}",
        version, active, system.dwNumberOfProcessors, ramMiB, Loader::get()->getAllMods().size());
}

class $modify(SeraphiumDirector, CCDirector) {
    void drawScene() {
        if (!sf_is_active()) {
            CCDirector::drawScene();
            return;
        }

        static thread_local Clock::time_point previous{};
        const auto start = Clock::now();
        const auto interval = previous == Clock::time_point{} ? 0 : ns(start - previous);
        previous = start;
        CCDirector::drawScene();
        const auto duration = ns(Clock::now() - start);
        if (!sf_record_frame(interval, duration)) {
            return;
        }
        const auto stats = sf_frame_stats();
        if (stats.samples == 0 || stats.mean_interval_ns == 0) {
            return;
        }
        log::info("Frames {} (window {}): {:.1f} FPS, mean {:.3f} ms, p99 {:.3f} ms, p99.9 {:.3f} ms, drawScene wall {:.3f} ms",
            stats.total_samples, stats.samples, 1e9 / stats.mean_interval_ns,
            stats.mean_interval_ns / 1e6, stats.p99_interval_ns / 1e6,
            stats.p999_interval_ns / 1e6, stats.mean_draw_ns / 1e6);
    }
};
