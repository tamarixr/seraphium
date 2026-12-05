#pragma once
#include "seraphium.h"
#include <cstdlib>
#include <cstring>

namespace seraphium {
inline unsigned short* asciiText(const char* text, int* size) noexcept {
    if (!text) return nullptr;
    // Bound the scan as well as the allocation. Longer text uses Cocos.
    const auto length = ::strnlen(text, 4097);
    if (length > 4096) return nullptr;
    if (!sf_ascii_check(reinterpret_cast<const uint8_t*>(text), static_cast<uint32_t>(length))) return nullptr;
    auto* output = static_cast<unsigned short*>(std::malloc((length + 1) * sizeof(unsigned short)));
    if (!output) return nullptr;
    if (!sf_ascii_widen(reinterpret_cast<const uint8_t*>(text),
            static_cast<uint32_t>(length), output, static_cast<uint32_t>(length + 1))) {
        std::free(output);
        return nullptr;
    }
    if (size) *size = static_cast<int>(length);
    return output;
}
}
