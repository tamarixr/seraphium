#pragma once
namespace cocos2d { class CCTextureAtlas; }
namespace seraphium {
void configureSpriteRenderer(bool requested) noexcept;
bool spriteRendererActive() noexcept;
bool drawAtlas(cocos2d::CCTextureAtlas* atlas,unsigned count,unsigned start);
void invalidateAtlas(const void* atlas) noexcept;
}
