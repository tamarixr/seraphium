#pragma once
#include <cstdint>

namespace seraphium {
class FrameClock {
    std::uint64_t m_session = 0;
    std::uint64_t m_previous = 0;
    bool m_hasPrevious = false;
public:
    std::uint64_t begin(std::uint64_t session, std::uint64_t now) noexcept {
        const auto interval = m_hasPrevious && m_session == session && now >= m_previous
            ? now - m_previous : 0;
        m_session = session;
        m_previous = now;
        m_hasPrevious = (session & 1) != 0;
        return m_hasPrevious ? interval : 0;
    }
};

class DrawScope {
    bool& m_entered;
    bool m_owner;
public:
    explicit DrawScope(bool& entered) noexcept : m_entered(entered), m_owner(!entered) {
        if (m_owner) m_entered = true;
    }
    ~DrawScope() { if (m_owner) m_entered = false; }
    DrawScope(DrawScope const&) = delete;
    DrawScope& operator=(DrawScope const&) = delete;
    bool owner() const noexcept { return m_owner; }
};
}
