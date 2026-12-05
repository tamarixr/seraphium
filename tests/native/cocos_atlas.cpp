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
void* APIENTRY previousRange(uint32_t target,intptr_t offset,intptr_t bytes,uint32_t){return mapRange(target,offset,bytes,6);}
GLuint atlasBuffer=0,atlasIndexBuffer=0;
unsigned handled=0;
unsigned forwarded=0;
seraphium::AtlasView view{};
seraphium::AtlasUploadApi api{};
void APIENTRY forward(uint32_t target,intptr_t offset,intptr_t bytes,const void* input) {
    ++forwarded; originalSub(target,offset,bytes,input);
}
void APIENTRY captureBuffers(GLsizei n,GLuint* buffers) { originalGen(n,buffers); if(n==2){atlasBuffer=buffers[0];atlasIndexBuffer=buffers[1];} }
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
    for(unsigned count:{512u,1024u,2000u,2048u,2560u,4096u,8192u}) {
        REQUIRE(resize(atlas,count));
        view={static_cast<const uint8_t*>(quads(atlas)),uint64_t(count)*sizeof(Quad),atlasBuffer};
        for(unsigned i=0;i<count;++i) {
            const float dx=1.8f/32,dy=1.8f/((count+31)/32);
            float x=-.9f+(i%32)*dx,y=-.9f+(i/32)*dy;
            Quad q{{x,y+dy,0,{255,255,255,255},0,1},{x,y,0,{255,255,255,255},0,0},
                {x+dx,y+dy,0,{255,255,255,255},1,1},{x+dx,y,0,{255,255,255,255},1,0}};
            if(!i)first=q;update(atlas,&q,i);
        }
        originalBytes.resize(view.capacity_bytes);rustBytes.resize(view.capacity_bytes);
        update(atlas,&first,0);glClear(GL_COLOR_BUFFER_BIT);draw(atlas,count,0);
        glReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,originalPixels.data());
        bind(0x8892,atlasBuffer);read(0x8892,0,originalBytes.size(),originalBytes.data());bind(0x8892,0);
        const auto previousHandled=handled,previousForwarded=forwarded;
        *subSlot=&stream;update(atlas,&first,0);glClear(GL_COLOR_BUFFER_BIT);draw(atlas,count,0);*subSlot=originalSub;
        glReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,rustPixels.data());
        bind(0x8892,atlasBuffer);read(0x8892,0,rustBytes.size(),rustBytes.data());
        int32_t usage=0,storage=0;api.get_buffer(0x8892,0x8765,&usage);api.get_buffer(0x8892,0x8764,&storage);bind(0x8892,0);
        REQUIRE(originalPixels==rustPixels && originalBytes==rustBytes);
        size_t visible=0;for(size_t pixel=0;pixel<rustPixels.size();pixel+=4)if(rustPixels[pixel]>200)++visible;
        REQUIRE(visible>5000);
        REQUIRE(usage==0x88E8 && uint64_t(storage)==view.capacity_bytes);
        const bool optimized=view.capacity_bytes>=192000;
        REQUIRE(handled==previousHandled+(optimized?1:0));REQUIRE(forwarded==previousForwarded+(optimized?0:1));
        std::vector<double> timings[3];
        for(unsigned trial=0;trial<9;++trial)for(unsigned order=0;order<3;++order){
            unsigned mode=(trial+order)%3;
            const bool previousOptimized=mode==1 && view.capacity_bytes>=262144;
            *subSlot=(mode==2 || previousOptimized)?&stream:originalSub;
            api.map=previousOptimized?&previousRange:mapRange;
            for(unsigned warm=0;warm<128;++warm){update(atlas,&first,0);draw(atlas,count,0);}
            const auto uploadedBefore=handled,forwardedBefore=forwarded;
            glFinish();const auto begin=std::chrono::steady_clock::now();
            for(unsigned frame=0;frame<1000;++frame){
                Quad moving=first;moving.tl.x+=(frame&1)?.001f:-.001f;
                update(atlas,&moving,0);draw(atlas,count,0);
            }
            glFinish();
            timings[mode].push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count()/1000);
            const auto expectedUploads=previousOptimized || (mode==2 && optimized)?1000u:0u;
            REQUIRE(handled==uploadedBefore+expectedUploads);
            REQUIRE(forwarded==forwardedBefore+(mode==2 && !optimized?1000:0));
            REQUIRE(glGetError()==GL_NO_ERROR);
        }
        *subSlot=originalSub;api.map=mapRange;
        unsigned wins=0;std::vector<double> paired;
        for(size_t trial=0;trial<timings[0].size();++trial){
            std::printf("COMPLETE_TRIAL,%u,%zu,%.4f,%.4f,%.4f,%s\n",count,trial,timings[0][trial],timings[1][trial],timings[2][trial],optimized?(view.capacity_bytes<262144?"replace":"range"):"forward");
            paired.push_back(timings[2][trial]/timings[1][trial]);
            if(timings[2][trial]<timings[1][trial])++wins;
        }
        std::sort(paired.begin(),paired.end());for(auto& row:timings)std::sort(row.begin(),row.end());
        std::printf("Complete Cocos %u quads %s: original %.2f us previous %.2f us new %.2f us paired-new/previous %.3f wins %u/9\n",count,optimized?(view.capacity_bytes<262144?"Rust replace":"Rust range"):"forwarded",timings[0][4],timings[1][4],timings[2][4],paired[4],wins);
    }
    for(unsigned start:{0u,100u}) {
        update(atlas,&first,0);glClear(GL_COLOR_BUFFER_BIT);draw(atlas,1024,start);
        glReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,originalPixels.data());
        bind(0x8892,atlasBuffer);read(0x8892,0,originalBytes.size(),originalBytes.data());bind(0x8892,0);
        const auto before=forwarded,uploaded=handled;
        *subSlot=&stream;update(atlas,&first,0);glClear(GL_COLOR_BUFFER_BIT);draw(atlas,1024,start);*subSlot=originalSub;
        glReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,rustPixels.data());
        bind(0x8892,atlasBuffer);read(0x8892,0,rustBytes.size(),rustBytes.data());bind(0x8892,0);
        REQUIRE(originalPixels==rustPixels && originalBytes==rustBytes);REQUIRE(handled==uploaded && forwarded==before+1);
    }
    REQUIRE(glGetError()==GL_NO_ERROR);
    std::puts("Complete small Cocos buffers passed: pixels, full VBO bytes, storage size/usage; partial prefix/offset calls preserved");
    REQUIRE(sf_game_renderer_ready());
    auto dirty=symbol<bool(*)(void*)>(cocos,"?isDirty@CCTextureAtlas@cocos2d@@QEAA_NXZ");
    auto setDirty=symbol<void(*)(void*,bool)>(cocos,"?setDirty@CCTextureAtlas@cocos2d@@QEAAX_N@Z");
    for(unsigned capacity:{512u,2048u,4096u}) {
        sf_game_forget_atlas(10001);REQUIRE(resize(atlas,capacity));
        view={static_cast<const uint8_t*>(quads(atlas)),uint64_t(capacity)*96,atlasBuffer};
        for(unsigned i=0;i<capacity;++i){Quad q=first;q.tl.x+=(i%31)*.001f;update(atlas,&q,i);}
        originalBytes.resize(view.capacity_bytes);rustBytes.resize(view.capacity_bytes);
        for(unsigned start:{0u,100u}) {
            const unsigned count=capacity-start;
            update(atlas,&first,0);glClear(GL_COLOR_BUFFER_BIT);draw(atlas,count,start);
            glReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,originalPixels.data());
            bind(0x8892,atlasBuffer);read(0x8892,0,originalBytes.size(),originalBytes.data());bind(0x8892,0);
            update(atlas,&first,0);const auto beforeDraws=*drawCounter;
            SfAtlasDraw d{view.vertices,view.capacity_bytes,10001,atlasBuffer,atlasIndexBuffer,count,start,uint8_t(dirty(atlas)),{}};
            glClear(GL_COLOR_BUFFER_BIT);REQUIRE(sf_game_draw_atlas(&d)==1);setDirty(atlas,false);++*drawCounter;
            glReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,rustPixels.data());
            bind(0x8892,atlasBuffer);read(0x8892,0,rustBytes.size(),rustBytes.data());bind(0x8892,0);
            REQUIRE(originalPixels==rustPixels && originalBytes==rustBytes);
            size_t visible=0;for(size_t px=0;px<rustPixels.size();px+=4)if(rustPixels[px]>200)++visible;REQUIRE(visible>0);
            REQUIRE(!dirty(atlas) && *drawCounter==beforeDraws+1);
            d.dirty=0;REQUIRE(sf_game_draw_atlas(&d)==1);
            REQUIRE(glGetError()==GL_NO_ERROR);
        }
    }
    const unsigned benchCount=4096;
    sf_game_forget_atlas(10002);REQUIRE(resize(atlas,benchCount));
    view={static_cast<const uint8_t*>(quads(atlas)),uint64_t(benchCount)*96,atlasBuffer};
    for(unsigned i=0;i<benchCount;++i)update(atlas,&first,i);
    draw(atlas,benchCount,0);
    GLint textureName=0;glGetIntegerv(GL_TEXTURE_BINDING_2D,&textureName);
    auto bindTexture=symbol<void(*)(unsigned)>(cocos,"?ccGLBindTexture2D@cocos2d@@YAXI@Z");
    auto enableAttributes=symbol<void(*)(unsigned)>(cocos,"?ccGLEnableVertexAttribs@cocos2d@@YAXI@Z");
    for(bool change:{false,true}) {
        std::vector<double> timings[3];
        for(unsigned trial=0;trial<9;++trial)for(unsigned order=0;order<3;++order) {
            const unsigned mode=(trial+order)%3;
            *subSlot=mode==1?&stream:originalSub;
            auto frame=[&](unsigned n) {
                if(change){Quad moving=first;moving.tl.x+=(n&1)?.001f:-.001f;update(atlas,&moving,0);}
                if(mode<2)draw(atlas,benchCount,0);
                else {
                    bindTexture(unsigned(textureName));enableAttributes(7);
                    SfAtlasDraw d{view.vertices,view.capacity_bytes,10002,atlasBuffer,atlasIndexBuffer,benchCount,0,uint8_t(dirty(atlas)),{}};
                    REQUIRE(sf_game_draw_atlas(&d)==1);setDirty(atlas,false);++*drawCounter;
                }
            };
            for(unsigned w=0;w<128;++w)frame(w);
            glFinish();const auto begin=std::chrono::steady_clock::now();
            for(unsigned n=0;n<1000;++n)frame(n);
            glFinish();timings[mode].push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count()/1000);
            REQUIRE(glGetError()==GL_NO_ERROR);
        }
        *subSlot=originalSub;
        for(unsigned trial=0;trial<9;++trial)std::printf("RUST_COCOS_TRIAL,%u,%u,%.4f,%.4f,%.4f\n",unsigned(change),trial,timings[0][trial],timings[1][trial],timings[2][trial]);
        for(auto& row:timings)std::sort(row.begin(),row.end());
        std::printf("Cocos 4096 dirty %u original %.2f us previous %.2f us Rust submission %.2f us new/previous %.3f\n",unsigned(change),timings[0][4],timings[1][4],timings[2][4],timings[2][4]/timings[1][4]);
    }
    sf_game_forget_atlas(10002);    sf_game_forget_atlas(10001);sf_game_renderer_release();
    std::puts("Installed Cocos versus full Rust atlas submission passed: 512/2048/4096 quads, offsets, resize, exact pixels/bytes, dirty and draw-count contract");
    // The host exits after its GL context is destroyed. No game files are changed.
}
