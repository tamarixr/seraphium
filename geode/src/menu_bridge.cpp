#include <Geode/Geode.hpp>
#include <Geode/modify/CCEGLView.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <Geode/modify/CCTouchDispatcher.hpp>
#include <Geode/modify/CCMouseDispatcher.hpp>
#include <Geode/modify/CCIMEDispatcher.hpp>
#include <windows.h>
#include <gl/GL.h>
#include <climits>
#include "seraphium.h"
#include "input_ownership.h"

using namespace geode::prelude;
static_assert(sizeof(SfMenuFrame) == 16);
static_assert(sizeof(SfMenuError) == 256);

namespace {
seraphium::KeyOwnership keys;
seraphium::TouchOwnership touchOwnership;

bool canShowMenu() {
    auto* play = PlayLayer::get();
    return !play || play->m_isPaused;
}

bool canOpen() {
    return canShowMenu()
        && !(GetAsyncKeyState(VK_LBUTTON) & 0x8000)
        && !(GetAsyncKeyState(VK_RBUTTON) & 0x8000)
        && !(GetAsyncKeyState(VK_MBUTTON) & 0x8000);
}

bool cursor(POINT& point) {
    auto* window = WindowFromDC(wglGetCurrentDC());
    return window && GetCursorPos(&point) && ScreenToClient(window, &point);
}

CCSet* forwardedTouches(CCSet* input, bool ending) {
    auto* forwarded = CCSet::create();
    for (auto it = input->begin(); it != input->end(); ++it) {
        auto* touch = static_cast<CCTouch*>(*it);
        if (!touchOwnership.owns(touch->getID())) forwarded->addObject(touch);
        else if (ending) touchOwnership.end(touch->getID());
    }
    return forwarded;
}

void presentMenu() noexcept {
    try {
        int width = 0, height = 0;
        if (sf_menu_is_open()) {
            auto* window = WindowFromDC(wglGetCurrentDC());
            if (!window || GetForegroundWindow() != window || !canShowMenu()) sf_menu_event(4, 0, 0);
            RECT client{};
            if (sf_menu_is_open()) {
                if (!GetClientRect(window, &client) || client.right <= 0 || client.bottom <= 0) return;
                width = client.right; height = client.bottom;
                static POINT previous{LONG_MIN, LONG_MIN};
                POINT current{};
                if (cursor(current) && (current.x != previous.x || current.y != previous.y)) {
                    sf_menu_event(6, static_cast<float>(current.x), static_cast<float>(current.y));
                    previous = current;
                }
            }
        }
        const auto result = sf_menu_frame(width, height, height > 0 ? height / 1080.f : 1.f);
        if (result.changed == 0 && (result.flags & 2) == 0) return;
        auto* mod = Mod::get();
        if (result.changed & 1) mod->setSettingValue("enabled", (result.preferences & 1) != 0);
        if (result.changed & 2) mod->setSettingValue("safe-mode", (result.preferences & 2) != 0);
        if (result.changed & 4) mod->setSettingValue("frame-recording", (result.preferences & 4) != 0);
        if (result.changed & 8) mod->setSettingValue("ascii-text", (result.preferences & 8) != 0);
        if (result.changed & 16) mod->setSettingValue("geometry-streaming", (result.preferences & 16) != 0);
        if (result.changed & 32) mod->setSettingValue("sprite-renderer", (result.preferences & 32) != 0);
        if (result.changed & 64) mod->setSettingValue("trigger-remaps", (result.preferences & 64) != 0);
        static bool reported = false;
        if ((result.flags & 2) && !reported) {
            const auto error = sf_menu_error();
            log::warn("Seraphium menu disabled until restart: {}", reinterpret_cast<char const*>(error.bytes));
            reported = true;
        }
    } catch (...) {
        sf_menu_event(4, 0, 0);
    }
}
}

class $modify(SeraphiumMenuView, CCEGLView) {
    void swapBuffers() {
        presentMenu();
        CCEGLView::swapBuffers();
    }
    void end() {
        sf_menu_release();
        CCEGLView::end();
    }
};

class $modify(SeraphiumMenuKeyboard, CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(enumKeyCodes key, bool down, bool repeat, double timestamp) {
        const auto code = static_cast<int>(key);
        if (keys.release(code, down)) return true;
        if (down && !repeat) keys.fresh(code);
        if (sf_menu_is_open() && !canShowMenu()) sf_menu_event(4, 0, 0);
        if (down && key == KEY_F10 && !repeat && !keys.forwarded(code)) {
            const bool wasOpen = sf_menu_is_open() != 0;
            if (wasOpen || canOpen()) {
                const bool nowOpen = sf_menu_toggle() != 0;
                if (wasOpen || nowOpen) { keys.capture(code); return true; }
            }
        }
        if (down && keys.captured(code) && (key == KEY_F10 || !sf_menu_is_open())) return true;
        if (down && sf_menu_is_open() && !keys.forwarded(code)) {
            keys.capture(code);
            if (key == KEY_Escape) sf_menu_event(4, 0, 0);
            else if (key == KEY_Tab) sf_menu_event((GetAsyncKeyState(VK_SHIFT) & 0x8000) ? 2 : 1, 0, 0);
            else if (key == KEY_Down || key == KEY_Right || key == KEY_ArrowDown || key == KEY_ArrowRight) sf_menu_event(1, 0, 0);
            else if (key == KEY_Up || key == KEY_Left || key == KEY_ArrowUp || key == KEY_ArrowLeft) sf_menu_event(2, 0, 0);
            else if (!repeat && (key == KEY_Enter || key == KEY_Space)) sf_menu_event(3, 0, 0);
            return true;
        }
        keys.forward(code, down);
        return CCKeyboardDispatcher::dispatchKeyboardMSG(key, down, repeat, timestamp);
    }
};

class $modify(SeraphiumMenuTouches, CCTouchDispatcher) {
    void touchesBegan(CCSet* input, CCEvent* event) {
        for (auto it = input->begin(); it != input->end(); ++it) touchOwnership.end(static_cast<CCTouch*>(*it)->getID());
        if (sf_menu_is_open() && (!canShowMenu() || input->count() > static_cast<int>(touchOwnership.remaining()))) sf_menu_event(4, 0, 0);
        if (sf_menu_is_open() && input->count() <= static_cast<int>(touchOwnership.remaining())) {
            for (auto it = input->begin(); it != input->end(); ++it) touchOwnership.begin(static_cast<CCTouch*>(*it)->getID());
            POINT point{};
            if (cursor(point)) sf_menu_event(5, static_cast<float>(point.x), static_cast<float>(point.y));
            return;
        }
        CCTouchDispatcher::touchesBegan(input, event);
    }
    void touchesMoved(CCSet* input, CCEvent* event) {
        if (touchOwnership.empty()) { CCTouchDispatcher::touchesMoved(input, event); return; }
        auto* forwarded = forwardedTouches(input, false);
        if (forwarded->count()) CCTouchDispatcher::touchesMoved(forwarded, event);
    }
    void touchesEnded(CCSet* input, CCEvent* event) {
        if (touchOwnership.empty()) { CCTouchDispatcher::touchesEnded(input, event); return; }
        auto* forwarded = forwardedTouches(input, true);
        if (forwarded->count()) CCTouchDispatcher::touchesEnded(forwarded, event);
    }
    void touchesCancelled(CCSet* input, CCEvent* event) {
        if (touchOwnership.empty()) { CCTouchDispatcher::touchesCancelled(input, event); return; }
        auto* forwarded = forwardedTouches(input, true);
        if (forwarded->count()) CCTouchDispatcher::touchesCancelled(forwarded, event);
    }
};

class $modify(SeraphiumMenuMouse, CCMouseDispatcher) {
    bool dispatchScrollMSG(float x, float y) {
        if (sf_menu_is_open() && !canShowMenu()) sf_menu_event(4, 0, 0);
        if (sf_menu_is_open()) return true;
        return CCMouseDispatcher::dispatchScrollMSG(x, y);
    }
};

class $modify(SeraphiumMenuIME, CCIMEDispatcher) {
    void dispatchInsertText(char const* text, int length, enumKeyCodes key) {
        if (sf_menu_is_open() && !canShowMenu()) sf_menu_event(4, 0, 0);
        if (sf_menu_is_open() || keys.captured(static_cast<int>(key))) return;
        CCIMEDispatcher::dispatchInsertText(text, length, key);
    }
    void dispatchDeleteBackward() {
        if (sf_menu_is_open() || keys.captured(KEY_Backspace)) return;
        CCIMEDispatcher::dispatchDeleteBackward();
    }
    void dispatchDeleteForward() {
        if (sf_menu_is_open() || keys.captured(KEY_Delete)) return;
        CCIMEDispatcher::dispatchDeleteForward();
    }
};
