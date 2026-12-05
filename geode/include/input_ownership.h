#pragma once
#include <array>
#include <bitset>
#include <cstddef>

namespace seraphium {
class KeyOwnership {
    std::bitset<2048> m_captured;
    std::bitset<2048> m_forwarded;
public:
    bool valid(int key) const { return key >= 0 && key < 2048; }
    bool captured(int key) const { return valid(key) && m_captured.test(key); }
    bool forwarded(int key) const { return valid(key) && m_forwarded.test(key); }
    void fresh(int key) { if (valid(key)) { m_captured.reset(key); m_forwarded.reset(key); } }
    void capture(int key) { if (valid(key)) m_captured.set(key); }
    void forward(int key, bool down) { if (valid(key)) m_forwarded.set(key, down); }
    bool release(int key, bool down) {
        if (!down && captured(key)) { m_captured.reset(key); return true; }
        return false;
    }
};

class TouchOwnership {
    std::array<int, 16> m_ids{};
    std::size_t m_size = 0;
public:
    std::size_t remaining() const { return m_ids.size() - m_size; }
    bool empty() const { return m_size == 0; }
    bool owns(int id) const {
        for (std::size_t i = 0; i < m_size; ++i) if (m_ids[i] == id) return true;
        return false;
    }
    bool begin(int id) {
        if (owns(id)) return true;
        if (remaining() == 0) return false;
        m_ids[m_size++] = id;
        return true;
    }
    void end(int id) {
        for (std::size_t i = 0; i < m_size; ++i) {
            if (m_ids[i] == id) { m_ids[i] = m_ids[--m_size]; return; }
        }
    }
};
}
