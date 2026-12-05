#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <chrono>
#include <atomic>
#include <cstdlib>
#include <string_view>
#include <windows.h>
#include "seraphium.h"
#include "frame_clock.h"
#include "performance.h"
#include "atlas_stream.h"
#include "sprite_renderer.h"
#include "trigger_remaps.h"

using namespace geode::prelude;
using Clock = std::chrono::steady_clock;

static_assert(sizeof(SfFrameStats) == 48);
static_assert(alignof(SfFrameStats) == 8);
static std::atomic_bool settingsPending{false};
static bool startupSafeMode = false;

static void applySettings() noexcept {
    try {
        auto* mod = Mod::get();
        const auto supported = Loader::get()->getGameVersion() == "2.2091";
        seraphium::configurePerformance(supported && !startupSafeMode
            && mod->getSettingValue<bool>("enabled")
            && !mod->getSettingValue<bool>("safe-mode")
            && mod->getSettingValue<bool>("ascii-text"));
        seraphium::configureAtlasStreaming(supported && !startupSafeMode
            && mod->getSettingValue<bool>("enabled") && !mod->getSettingValue<bool>("safe-mode")
            && mod->getSettingValue<bool>("geometry-streaming"));
        const bool optimize=supported && !startupSafeMode && mod->getSettingValue<bool>("enabled") && !mod->getSettingValue<bool>("safe-mode");
        seraphium::configureSpriteRenderer(optimize && mod->getSettingValue<bool>("sprite-renderer"));
        seraphium::configureTriggerRemaps(optimize && mod->getSettingValue<bool>("trigger-remaps"));
        sf_initialize(supported,
            mod->getSettingValue<bool>("enabled"),
            startupSafeMode || mod->getSettingValue<bool>("safe-mode"),
            mod->getSettingValue<bool>("frame-recording"));
        sf_menu_configure(supported, startupSafeMode,
            mod->getSettingValue<bool>("enabled"), mod->getSettingValue<bool>("safe-mode"),
            mod->getSettingValue<bool>("frame-recording"), mod->getSettingValue<bool>("ascii-text"),
            mod->getSettingValue<bool>("geometry-streaming"),
            mod->getSettingValue<bool>("sprite-renderer"), mod->getSettingValue<bool>("trigger-remaps"));
    } catch (...) {
        seraphium::configurePerformance(false);
        seraphium::configureAtlasStreaming(false);
        seraphium::configureSpriteRenderer(false);
        seraphium::configureTriggerRemaps(false);
        sf_disable();
        sf_menu_configure(0, 1, 0, 1, 0, 0, 0, 0, 0);
    }
}

static uint64_t ns(Clock::duration duration) noexcept {
    auto count = std::chrono::duration_cast<std::chrono::nanoseconds>(duration).count();
    return count > 0 ? static_cast<uint64_t>(count) : 0;
}

$on_mod(Loaded) {
    const auto version = Loader::get()->getGameVersion();
    const auto* safeEnv = std::getenv("SERAPHIUM_SAFE_MODE");
    startupSafeMode = (safeEnv && std::string_view(safeEnv) == "1")
        || (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
    applySettings();
    for (auto key : {"enabled", "safe-mode", "frame-recording", "ascii-text", "geometry-streaming", "sprite-renderer", "trigger-remaps"}) {
        listenForSettingChanges<bool>(key, [](bool) {
            settingsPending.store(true, std::memory_order_release);
        });
    }

    SYSTEM_INFO system{};
    GetSystemInfo(&system);
    MEMORYSTATUSEX memory{};
    memory.dwLength = sizeof(memory);
    const auto ramMiB = GlobalMemoryStatusEx(&memory) ? memory.ullTotalPhys / 1048576 : 0;
    log::info("Seraphium alpha: GD {}, recording {}, logical CPUs {}, RAM MiB {}, mods enumerated {}",
        version, sf_is_active() != 0, system.dwNumberOfProcessors, ramMiB, Loader::get()->getAllMods().size());
}

class $modify(SeraphiumDirector, CCDirector) {
    void drawScene() {
        static thread_local bool entered = false;
        seraphium::DrawScope scope(entered);
        if (!scope.owner()) {
            CCDirector::drawScene();
            return;
        }
        static bool firstFrame = true;
        if (settingsPending.exchange(false, std::memory_order_acq_rel) || firstFrame) {
            firstFrame = false;
            applySettings();
        }
        const auto session = sf_session();
        static thread_local seraphium::FrameClock frameClock;
        if ((session & 1) == 0) {
            frameClock.begin(session, 0);
            CCDirector::drawScene();
            return;
        }

        const auto start = Clock::now();
        const auto interval = frameClock.begin(session, ns(start.time_since_epoch()));
        CCDirector::drawScene();
        const auto duration = ns(Clock::now() - start);
        const auto stats = sf_record_frame_report(session, interval, duration);
        if (stats.samples == 0 || stats.mean_interval_ns == 0) {
            return;
        }
        log::info("Frames {} (window {}): {:.1f} FPS, mean {:.3f} ms, p99 {:.3f} ms, p99.9 {:.3f} ms, drawScene wall {:.3f} ms, dropped samples {}",
            stats.total_samples, stats.samples, 1e9 / stats.mean_interval_ns,
            stats.mean_interval_ns / 1e6, stats.p99_interval_ns / 1e6,
            stats.p999_interval_ns / 1e6, stats.mean_draw_ns / 1e6, sf_dropped_samples());
    }
};
