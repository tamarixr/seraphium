#pragma once
namespace seraphium {
void configureAtlasStreaming(bool enabled) noexcept;
bool ownsAtlasUploadSlot(const void* pointer) noexcept;
}
