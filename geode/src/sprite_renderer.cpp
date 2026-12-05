#include <Geode/Geode.hpp>
#include <Geode/modify/CCSprite.hpp>
#include <windows.h>
#include <gl/GL.h>
#include <atomic>
#include <string>
#include <string_view>
#include <cstring>
#include "sprite_renderer.h"
#include "seraphium.h"
#include "atlas_stream.h"
#include "atlas_registry.h"
using namespace geode::prelude;
namespace {
std::atomic_bool requested{false};
std::atomic_bool failed{false};
seraphium::AtlasRegistry registry(&sf_game_forget_atlas);
HGLRC ownerContext=nullptr;
DWORD ownerThread=0;
unsigned* drawCounter=nullptr;
using DeleteBuffers=void(APIENTRY*)(GLsizei,const GLuint*);
DeleteBuffers originalDelete=nullptr;
void APIENTRY deleteBuffers(GLsizei count,const GLuint* buffers) {
    if(ownerContext==wglGetCurrentContext() && ownerThread==GetCurrentThreadId())registry.deleted(count,buffers);
    else if(requested.load(std::memory_order_relaxed))failed=true;
    originalDelete(count,buffers);
}
bool installDeleteObserver() {
    auto slot=reinterpret_cast<DeleteBuffers*>(GetProcAddress(GetModuleHandleW(L"glew32.dll"),"__glewDeleteBuffers"));
    if(!slot || !*slot)return false;
    if(originalDelete)return *slot==&deleteBuffers;
    originalDelete=*slot;
    if(reinterpret_cast<void*>(originalDelete)!=reinterpret_cast<void*>(wglGetProcAddress("glDeleteBuffers")))return false;
    DeleteBuffers detour=&deleteBuffers;
    std::vector<uint8_t> bytes(sizeof(detour));std::memcpy(bytes.data(),&detour,sizeof(detour));
    return Mod::get()->patch(slot,bytes).isOk();
}
bool conflict() {
    const auto cocos=GetModuleHandleW(L"libcocos2d.dll");
    const char* names[]={"?drawNumberOfQuads@CCTextureAtlas@cocos2d@@QEAAXII@Z","?draw@CCSprite@cocos2d@@UEAAXXZ",
        "?ccGLBindTexture2D@cocos2d@@YAXI@Z","?ccGLEnableVertexAttribs@cocos2d@@YAXI@Z"};
    auto glew=GetModuleHandleW(L"glew32.dll");
    for(auto name:{"BindBuffer","BufferSubData","BufferData","VertexAttribPointer","MapBufferRange","UnmapBuffer","DeleteBuffers"}) {
        std::string slotName=std::string("__glew")+name,glName=std::string("gl")+name;
        auto slot=reinterpret_cast<void**>(GetProcAddress(glew,slotName.c_str()));
        if(!slot || !*slot)return true;
        if(std::string_view(name)=="BufferSubData" && seraphium::ownsAtlasUploadSlot(*slot))continue;
        if(std::string_view(name)=="DeleteBuffers" && *slot==reinterpret_cast<void*>(&deleteBuffers))continue;
        if(*slot!=reinterpret_cast<void*>(wglGetProcAddress(glName.c_str())))return true;
    }
    for (auto* mod:Loader::get()->getAllMods()) {
        if(mod==Mod::get())continue;
        for(auto* hook:mod->getHooks()) {
            for(auto name:names)if(hook->getAddress()==reinterpret_cast<uintptr_t>(GetProcAddress(cocos,name)))return true;
            for(auto name:{"glBindBuffer","glBufferSubData","glBufferData","glVertexAttribPointer","glDrawElements","glDrawArrays","glDeleteBuffers"}) {
                auto p=wglGetProcAddress(name);
                if(reinterpret_cast<uintptr_t>(p)<=3 || reinterpret_cast<intptr_t>(p)==-1)p=GetProcAddress(GetModuleHandleW(L"opengl32.dll"),name);
                if(hook->getAddress()==reinterpret_cast<uintptr_t>(p))return true;
                auto exported=GetProcAddress(GetModuleHandleW(L"opengl32.dll"),name);
                if(exported && hook->getAddress()==reinterpret_cast<uintptr_t>(exported))return true;
            }
        }
    }
    return false;
}
bool prepare() noexcept {
    try {
    if(!requested.load(std::memory_order_relaxed)||failed)return false;
    auto context=wglGetCurrentContext();
    if(!context)return false;
    if(ownerContext && (context!=ownerContext || ownerThread!=GetCurrentThreadId())) {
        failed=true;log::warn("Rust sprite renderer quarantined: context or owner thread changed");return false;
    }
    if(!ownerContext) {
        if(conflict()){failed=true;log::warn("Rust sprite renderer disabled: overlapping render hooks");return false;}
        drawCounter=reinterpret_cast<unsigned*>(GetProcAddress(GetModuleHandleW(L"libcocos2d.dll"),"?g_uNumberOfDraws@@3IA"));
        if(!drawCounter || !sf_game_renderer_ready()) {
            failed=true;log::warn("Rust sprite renderer unavailable on this context");return false;
        }
        if(!installDeleteObserver()){failed=true;log::warn("Rust sprite renderer disabled: buffer lifetime slot unavailable");return false;}
        ownerContext=context;ownerThread=GetCurrentThreadId();
        log::info("Rust atlas and individual sprite submission enabled (experimental)");
    }
    return true;
    } catch(...) { failed=true;return false; }
}
}
void seraphium::invalidateAtlas(const void* atlas) noexcept {
    if(!ownerContext)return;
    if(ownerContext==wglGetCurrentContext() && ownerThread==GetCurrentThreadId())registry.invalidate(atlas);
    else if(requested.load(std::memory_order_relaxed))failed=true;
}
bool seraphium::spriteRendererActive() noexcept { return requested.load(std::memory_order_relaxed)&&!failed; }
void seraphium::configureSpriteRenderer(bool active) noexcept {
    try {
        if(ownerContext && ownerContext==wglGetCurrentContext() && ownerThread==GetCurrentThreadId()) {
            if(!active) {registry.clear();sf_game_renderer_release();}
            if(active && conflict()) {failed=true;log::warn("Rust sprite renderer disabled: overlapping render hooks");}
        }
        requested.store(active,std::memory_order_relaxed);
    } catch(...) { requested=false;failed=true; }
}
bool seraphium::drawAtlas(CCTextureAtlas* atlas,unsigned count,unsigned start) {
    if(!prepare() || !count || !atlas->m_pQuads || !atlas->m_pTexture || atlas->m_uCapacity>16384
        || uint64_t(start)+count>atlas->m_uTotalQuads || atlas->m_uTotalQuads>atlas->m_uCapacity) return false;
    SfAtlasDraw draw{reinterpret_cast<const uint8_t*>(atlas->m_pQuads),uint64_t(atlas->m_uCapacity)*96,registry.get(atlas,atlas->m_pBuffersVBO[0],atlas->m_pBuffersVBO[1]),
        atlas->m_pBuffersVBO[0],atlas->m_pBuffersVBO[1],count,start,uint8_t(atlas->m_bDirty),{}};
    ccGLBindTexture2D(atlas->m_pTexture->getName());
    ccGLEnableVertexAttribs(kCCVertexAttribFlag_PosColorTex);
    const auto status=sf_game_draw_atlas(&draw);
    if(!(status&1))return false;
    atlas->m_bDirty=false;
    ++*drawCounter;
    if(status!=1)failed=true;
    return true;
}
class $modify(SeraphiumSpriteDraw,CCSprite) {
    void draw() {
        if(!prepare()) { CCSprite::draw();return; }
        if(m_bDontDraw || !m_bVisible)return;
        ccGLEnable(m_eGLServerState);
        getShaderProgram();
        getShaderProgram()->use();
        getShaderProgram()->setUniformsForBuiltins();
        ccGLBlendFunc(m_sBlendFunc.src,m_sBlendFunc.dst);
        ccGLBindTexture2D(m_pobTexture->getName());
        ccGLEnableVertexAttribs(kCCVertexAttribFlag_PosColorTex);
        if(sf_game_draw_sprite(reinterpret_cast<const uint8_t*>(&m_sQuad))) {++*drawCounter;return;}
        failed=true;
        CCSprite::draw();
    }
};
