#include <Geode/Geode.hpp>
#include <Geode/modify/CCTextureAtlas.hpp>
#include <windows.h>
#include <gl/GL.h>
#include <atomic>
#include <cstring>
#include "seraphium.h"
#include "atlas_stream.h"
#include "atlas_upload.h"
#include "sprite_renderer.h"

using namespace geode::prelude;
namespace {
static_assert(sizeof(ccV3F_C4B_T2F_Quad)==96);
using SubData = void(APIENTRY*)(GLenum, intptr_t, intptr_t, const void*);
using GetBuffer = void(APIENTRY*)(GLenum, GLenum, GLint*);
using BufferData = void(APIENTRY*)(GLenum, intptr_t, const void*, GLenum);
std::atomic_bool requested{false};
std::atomic_bool checkConflicts{true};
std::atomic_bool failed{false};
SubData original = nullptr;
SfMapRange mapRange = nullptr;
SfUnmap unmapBuffer = nullptr;
GetBuffer getBuffer = nullptr;
BufferData bufferData = nullptr;
HGLRC ownerContext = nullptr;
DWORD ownerThread = 0;
thread_local CCTextureAtlas* currentAtlas = nullptr;

bool foreignHook() {
    for (auto* mod : Loader::get()->getAllMods()) {
        if (mod == Mod::get()) continue;
        for (auto* hook : mod->getHooks())
            if (hook->getAddress() == reinterpret_cast<uintptr_t>(original)) return true;
    }
    return false;
}
void quarantine(const char* reason) {
    failed = true;
    log::warn("Geometry streaming disabled until restart: {}", reason);
}
void APIENTRY upload(GLenum target, intptr_t offset, intptr_t size, const void* input) {
    auto* atlas = currentAtlas;
    if (!requested.load(std::memory_order_relaxed) || failed || !atlas || target != GL_ARRAY_BUFFER
        || size < 192000 || size > 67108864 || offset < 0 || !input
        || (size<262144 && (offset!=0 || uint64_t(size)!=uint64_t(atlas->m_uCapacity)*sizeof(ccV3F_C4B_T2F_Quad)))
        || ownerThread != GetCurrentThreadId() || ownerContext != wglGetCurrentContext()) {
        original(target,offset,size,input); return;
    }
    const seraphium::AtlasView view{reinterpret_cast<const uint8_t*>(atlas->m_pQuads),
        uint64_t(atlas->m_uCapacity)*sizeof(ccV3F_C4B_T2F_Quad),atlas->m_pBuffersVBO[0]};
    const seraphium::AtlasUploadApi api{&glGetIntegerv,getBuffer,bufferData,original,mapRange,unmapBuffer};
    const auto result=seraphium::dispatchAtlasUpload(view,api,target,offset,size,input);
    if(result==seraphium::AtlasUploadResult::MapFailed) quarantine("vertex-buffer mapping failed");
    if(result==seraphium::AtlasUploadResult::ContentsLost) quarantine("driver reported lost mapped-buffer contents");
}
bool prepare() {
    if (failed || !requested.load(std::memory_order_relaxed)) return false;
    const auto context=wglGetCurrentContext();
    if (!context) return false;
    if (original) {
        if (context!=ownerContext || GetCurrentThreadId()!=ownerThread) {
            quarantine("render context or owner thread changed"); return false;
        }
        if (checkConflicts.exchange(false) && foreignHook()) {
            quarantine("another mod hooks the buffer-upload function"); return false;
        }
        return true;
    }
    auto slot=reinterpret_cast<SubData*>(GetProcAddress(GetModuleHandleW(L"glew32.dll"),"__glewBufferSubData"));
    if (!slot || !*slot) { quarantine("Cocos GLEW upload slot unavailable"); return false; }
    original=*slot;
    if (reinterpret_cast<void*>(original)!=reinterpret_cast<void*>(wglGetProcAddress("glBufferSubData"))) {
        quarantine("another component replaced the GLEW upload slot"); return false;
    }
    mapRange=reinterpret_cast<SfMapRange>(wglGetProcAddress("glMapBufferRange"));
    unmapBuffer=reinterpret_cast<SfUnmap>(wglGetProcAddress("glUnmapBuffer"));
    getBuffer=reinterpret_cast<GetBuffer>(wglGetProcAddress("glGetBufferParameteriv"));
    bufferData=reinterpret_cast<BufferData>(wglGetProcAddress("glBufferData"));
    auto valid=[](auto p){return reinterpret_cast<uintptr_t>(p)>3 && reinterpret_cast<intptr_t>(p)!=-1;};
    if (!valid(mapRange)||!valid(unmapBuffer)||!valid(getBuffer)||!valid(bufferData)||foreignHook()) {
        quarantine("unsupported GL functions or upload-hook conflict"); return false;
    }
    SubData detour=&upload;
    std::vector<uint8_t> bytes(sizeof(detour)); std::memcpy(bytes.data(),&detour,sizeof(detour));
    auto patch=Mod::get()->patch(slot,bytes);
    if (patch.isErr()) { quarantine("GLEW upload slot already patched or unavailable"); return false; }
    ownerContext=context; ownerThread=GetCurrentThreadId();
    log::info("Rust geometry streaming active: large ranges and complete medium buffers");
    return true;
}
}
bool seraphium::ownsAtlasUploadSlot(const void* pointer) noexcept {
    return original && pointer==reinterpret_cast<const void*>(&upload);
}
void seraphium::configureAtlasStreaming(bool active) noexcept {
    requested.store(active,std::memory_order_relaxed);
    checkConflicts.store(true,std::memory_order_relaxed);
}
class $modify(SeraphiumAtlasStream, CCTextureAtlas) {
    bool initWithTexture(CCTexture2D* texture,unsigned int capacity) {
        seraphium::invalidateAtlas(this);
        return CCTextureAtlas::initWithTexture(texture,capacity);
    }
    bool resizeCapacity(unsigned int capacity) {
        seraphium::invalidateAtlas(this);
        return CCTextureAtlas::resizeCapacity(capacity);
    }
    void drawNumberOfQuads(unsigned int count, unsigned int start) {
        if(seraphium::spriteRendererActive() && seraphium::drawAtlas(this,count,start)) return;
        bool active=false;
        try { active=prepare(); } catch (...) { failed=true; }
        struct Scope {
            CCTextureAtlas* previous;
            Scope(CCTextureAtlas* atlas):previous(currentAtlas){currentAtlas=atlas;}
            ~Scope(){currentAtlas=previous;}
        } scope(active ? this : nullptr);
        CCTextureAtlas::drawNumberOfQuads(count,start);
    }
};
