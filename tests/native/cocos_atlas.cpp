#include <windows.h>
#include <gl/GL.h>
#include "seraphium.h"
#include "atlas_upload.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include <chrono>
#define REQUIRE(v) do { if(!(v)){std::fprintf(stderr,"Cocos atlas check failed: %d\n",__LINE__);std::exit(1);} } while(0)
namespace {
using Gen = void(APIENTRY*)(GLsizei,GLuint*);
using Sub = void(APIENTRY*)(GLenum,intptr_t,intptr_t,const void*);
Gen originalGen;
Sub originalSub;
SfMapRange mapRange;
SfUnmap unmap;
void* APIENTRY failMap(uint32_t,intptr_t,intptr_t,uint32_t){return nullptr;}
uint8_t APIENTRY lostContents(uint32_t target){REQUIRE(unmap(target));return 0;}
GLuint atlasBuffer=0;
unsigned handled=0;
unsigned forwarded=0;
seraphium::AtlasView view{};
seraphium::AtlasUploadApi api{};
void APIENTRY forward(uint32_t target,intptr_t offset,intptr_t bytes,const void* input) {
    ++forwarded; originalSub(target,offset,bytes,input);
}
void APIENTRY captureBuffers(GLsizei n,GLuint* buffers) { originalGen(n,buffers); if(n==2)atlasBuffer=buffers[0]; }
void APIENTRY stream(GLenum target,intptr_t offset,intptr_t bytes,const void* input) {
    const auto result=seraphium::dispatchAtlasUpload(view,api,target,offset,bytes,input);
    if(result==seraphium::AtlasUploadResult::Uploaded) ++handled;
}
template<class T> T symbol(HMODULE module,const char* name) {auto p=GetProcAddress(module,name);REQUIRE(p);return reinterpret_cast<T>(p);}
struct Vertex {float x,y,z;uint8_t color[4];float u,v;};
struct Quad {Vertex tl,bl,tr,br;};
static_assert(sizeof(Quad)==96);
}
void cocosAtlas(const char* dllPath,const char* logoPath) {
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
    wchar_t system[MAX_PATH]; REQUIRE(GetSystemDirectoryW(system,MAX_PATH));
    const auto xinput=std::wstring(system)+L"\\XInput1_4.dll";
    REQUIRE(LoadLibraryExW(xinput.c_str(),nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32));
    const int length=MultiByteToWideChar(CP_UTF8,0,dllPath,-1,nullptr,0); REQUIRE(length>0);
    std::wstring path(length,L'\0'); REQUIRE(MultiByteToWideChar(CP_UTF8,0,dllPath,-1,path.data(),length));
    auto cocos=LoadLibraryExW(path.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS); REQUIRE(cocos);
    auto glew=GetModuleHandleW(L"glew32.dll"); REQUIRE(glew);
    REQUIRE(symbol<unsigned(*)()>(glew,"glewInit")()==0);
    while(glGetError()!=GL_NO_ERROR) {}
    auto genSlot=symbol<Gen*>(glew,"__glewGenBuffers");originalGen=*genSlot;*genSlot=&captureBuffers;
    auto create=symbol<void*(*)(const char*,unsigned)>(cocos,"?create@CCTextureAtlas@cocos2d@@SAPEAV12@PEBDI@Z");
    auto update=symbol<void(*)(void*,Quad*,unsigned)>(cocos,"?updateQuad@CCTextureAtlas@cocos2d@@QEAAXPEAU_ccV3F_C4B_T2F_Quad@2@I@Z");
    auto draw=symbol<void(*)(void*,unsigned,unsigned)>(cocos,"?drawNumberOfQuads@CCTextureAtlas@cocos2d@@QEAAXII@Z");
    auto quads=symbol<void*(*)(void*)>(cocos,"?getQuads@CCTextureAtlas@cocos2d@@UEAAPEAU_ccV3F_C4B_T2F_Quad@2@XZ");
    auto resize=symbol<bool(*)(void*,unsigned)>(cocos,"?resizeCapacity@CCTextureAtlas@cocos2d@@QEAA_NI@Z");
    auto drawCounter=symbol<unsigned*>(cocos,"?g_uNumberOfDraws@@3IA");
    auto atlas=create(logoPath,4096);REQUIRE(atlas); REQUIRE(atlasBuffer); *genSlot=originalGen;
    Quad first{};
    for(unsigned i=0;i<3000;++i) {
        float x=-.95f+(i%60)*1.9f/60, y=-.95f+(i/60)*1.9f/50;
        Quad q{{x,y+.03f,0,{255,255,255,255},0,1},{x,y,0,{255,255,255,255},0,0},
            {x+.03f,y+.03f,0,{255,255,255,255},1,1},{x+.03f,y,0,{255,255,255,255},1,0}};
        if(i==0) first=q;
        update(atlas,&q,i);
    }
    auto bind=reinterpret_cast<void(APIENTRY*)(GLenum,GLuint)>(wglGetProcAddress("glBindBuffer"));
    auto read=reinterpret_cast<void(APIENTRY*)(GLenum,intptr_t,intptr_t,void*)>(wglGetProcAddress("glGetBufferSubData"));
    mapRange=reinterpret_cast<SfMapRange>(wglGetProcAddress("glMapBufferRange"));
    unmap=reinterpret_cast<SfUnmap>(wglGetProcAddress("glUnmapBuffer"));
    auto subSlot=symbol<Sub*>(glew,"__glewBufferSubData"); originalSub=*subSlot;
    api={&glGetIntegerv,
        reinterpret_cast<decltype(api.get_buffer)>(wglGetProcAddress("glGetBufferParameteriv")),
        reinterpret_cast<decltype(api.buffer_data)>(wglGetProcAddress("glBufferData")),&forward,mapRange,unmap};
    view={static_cast<const uint8_t*>(quads(atlas)),4096*sizeof(Quad),atlasBuffer};
    std::vector<uint8_t> originalPixels(128*128*4),rustPixels(originalPixels.size());
    std::vector<uint8_t> originalBytes(4096*sizeof(Quad)),rustBytes(originalBytes.size());
    for(unsigned scenario=0;scenario<7;++scenario) {
        if(scenario==2) {
            REQUIRE(resize(atlas,8192));
            view.vertices=static_cast<const uint8_t*>(quads(atlas)); view.capacity_bytes=8192*sizeof(Quad);
            originalBytes.resize(view.capacity_bytes);rustBytes.resize(view.capacity_bytes);
        }
        const auto start=scenario==1 ? 100u:0u;
        const auto before=*drawCounter;
        update(atlas,&first,0); glClear(GL_COLOR_BUFFER_BIT); draw(atlas,3000-start,start);
        glReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,originalPixels.data());
        bind(0x8892,atlasBuffer); read(0x8892,0,originalBytes.size(),originalBytes.data()); bind(0x8892,0);
        *subSlot=&stream;
        const auto valid=view;
        if(scenario==3) view.vertices=nullptr;
        if(scenario==4) ++view.buffer;
        if(scenario==5) api.map=&failMap;
        if(scenario==6) api.unmap=&lostContents;
        update(atlas,&first,0); glClear(GL_COLOR_BUFFER_BIT); draw(atlas,3000-start,start);
        glReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,rustPixels.data());
        bind(0x8892,atlasBuffer); read(0x8892,0,rustBytes.size(),rustBytes.data()); bind(0x8892,0);
        *subSlot=originalSub;
        view=valid;
        api.map=mapRange;api.unmap=unmap;
        REQUIRE(originalPixels==rustPixels); REQUIRE(originalBytes==rustBytes);
        size_t red=0; for(size_t i=0;i<rustPixels.size();i+=4) if(rustPixels[i]>200)++red;
        REQUIRE(red>5000); REQUIRE(glGetError()==GL_NO_ERROR); REQUIRE(*drawCounter==before+2);
    }
    REQUIRE(handled==3); REQUIRE(forwarded==4);
    const auto uploads=handled+forwarded,draws=*drawCounter;
    *subSlot=&stream;draw(atlas,3000,0);draw(atlas,0,0);*subSlot=originalSub;
    REQUIRE(handled+forwarded==uploads);REQUIRE(*drawCounter==draws+1);
    std::printf("Installed Cocos atlas passed: indexed quads, offset draws, resize, exact pixels/VBO bytes/draw counts; %u Rust uploads, %u guarded fallbacks\n",handled,forwarded);
    for(unsigned start:{0u,100u}) {
        std::vector<double> timings[2];
        for(unsigned trial=0;trial<9;++trial) for(unsigned order=0;order<2;++order) {
            unsigned mode=(trial+order)%2;
            *subSlot=mode?&stream:originalSub;
            const auto uploadedBefore=handled,forwardedBefore=forwarded;
            glFinish(); const auto begin=std::chrono::steady_clock::now();
            for(unsigned frame=0;frame<100;++frame) {
                update(atlas,&first,0);
                draw(atlas,3000-start,start);
            }
            glFinish();
            timings[mode].push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count()/100);
            REQUIRE(handled==uploadedBefore+(mode?100:0));REQUIRE(forwarded==forwardedBefore);
            REQUIRE(glGetError()==GL_NO_ERROR);
        }
        *subSlot=originalSub;
        for(auto& row:timings)std::sort(row.begin(),row.end());
        std::printf("Installed Cocos %u quads start %u: original %.2f us Rust adapter %.2f us ratio %.3f\n",3000-start,start,timings[0][4],timings[1][4],timings[1][4]/timings[0][4]);
    }
    // The host exits after its GL context is destroyed. No game files are changed.
}
