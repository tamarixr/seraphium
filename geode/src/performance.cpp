#include <Geode/Geode.hpp>
#include <Geode/cocos/support/ccUTF8.h>
#include "ascii_text.h"
#include "performance.h"
#include <atomic>

using namespace geode::prelude;

namespace {
std::atomic_bool enabled{false};
bool installed = false;
bool conflict = false;

unsigned short* convertText(const char* text, int* size) {
    if (enabled.load(std::memory_order_relaxed)) {
        if (auto* result = seraphium::asciiText(text, size)) return result;
    }
    return cocos2d::cc_utf8_to_utf16(text, size);
}
}

void seraphium::configurePerformance(bool requested) noexcept {
    try {
        const auto address = reinterpret_cast<uintptr_t>(&cocos2d::cc_utf8_to_utf16);
        // Check at configuration boundaries, never on the text hot path.
        // If another mod owns this converter, leave its callbacks in control.
        for (auto* mod : Loader::get()->getAllMods()) {
            if (mod == Mod::get()) continue;
            for (auto* hook : mod->getHooks()) {
                if (hook->getAddress() == address) conflict = true;
            }
        }
        if (!installed && requested && !conflict) {
            auto result = Mod::get()->hook(reinterpret_cast<void*>(address),
                &convertText, "Seraphium ASCII text conversion");
            installed = result.isOk();
            if (!installed) log::warn("ASCII text optimization unavailable: {}", result.unwrapErr());
        }
        const auto active = requested && installed && !conflict;
        if (enabled.exchange(active, std::memory_order_relaxed) != active) {
            log::info("ASCII text optimization {}", active ? "enabled" : "disabled");
        }
        if (conflict) log::info("ASCII text optimization disabled: another mod hooks text conversion");
    } catch (...) {
        enabled.store(false, std::memory_order_relaxed);
    }
}
