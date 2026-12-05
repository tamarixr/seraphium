#include <Geode/Geode.hpp>
#include <Geode/modify/CCTextureAtlas.hpp>
#include <windows.h>
#include <gl/GL.h>
#include <atomic>
#include <cstring>
#include "seraphium.h"
#include "atlas_stream.h"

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
        || size < 262144 || size > 67108864 || offset < 0 || !input
        || ownerThread != GetCurrentThreadId() || ownerContext != wglGetCurrentContext()) {
        original(target,offset,size,input); return;
    }
    const uint64_t capacity = uint64_t(atlas->m_uCapacity) * sizeof(ccV3F_C4B_T2F_Quad);
    if (!atlas->m_pQuads || uint64_t(offset)+uint64_t(size)>capacity
        || uint64_t(offset)+uint64_t(size)>134217728
        || input != reinterpret_cast<const uint8_t*>(atlas->m_pQuads)+offset) {
        original(target,offset,size,input); return;
    }
    GLint bound=0, storage=0, mapped=0;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&bound);
    getBuffer(target,GL_BUFFER_SIZE,&storage);
    getBuffer(target,GL_BUFFER_MAPPED,&mapped);
    if (GLuint(bound)!=atlas->m_pBuffersVBO[0] || mapped || storage<0
        || uint64_t(offset)+uint64_t(size)>uint64_t(storage)) {
        original(target,offset,size,input); return;
    }
    const auto status=sf_stream_upload(static_cast<const uint8_t*>(input),offset,size,mapRange,unmapBuffer);
    if (status==1) return;
    quarantine(status==2 ? "driver reported lost mapped-buffer contents" : "range mapping failed");
    if (status==2) {
        // A failed unmap invalidates the buffer. Rebuild its CPU-authoritative atlas
        // data; do not replay a scene or repeat a draw that already happened.
        bufferData(target,static_cast<intptr_t>(capacity),atlas->m_pQuads,GL_DYNAMIC_DRAW);
    }
    original(target,offset,size,input);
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
    log::info("Rust geometry streaming active for atlas uploads of at least 256 KiB");
    return true;
}
}
void seraphium::configureAtlasStreaming(bool active) noexcept {
    requested.store(active,std::memory_order_relaxed);
    checkConflicts.store(true,std::memory_order_relaxed);
}
class $modify(SeraphiumAtlasStream, CCTextureAtlas) {
    void drawNumberOfQuads(unsigned int count, unsigned int start) {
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
