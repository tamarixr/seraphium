#include <windows.h>
#include "seraphium.h"
#include <gl/GL.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#define CHECK(v) do { if (!(v)) { std::fprintf(stderr,"atlas check failed: %d\n",__LINE__); std::exit(1); } } while (0)
static SfUnmap realUnmap = nullptr;
static void* APIENTRY failMap(uint32_t, intptr_t, intptr_t, uint32_t) { return nullptr; }
static uint8_t APIENTRY reportLostContents(uint32_t target) { CHECK(realUnmap(target)); return 0; }
template<class T> T proc(const char* name) {
    auto p = wglGetProcAddress(name);
    CHECK(reinterpret_cast<uintptr_t>(p)>3 && reinterpret_cast<intptr_t>(p)!=-1);
    return reinterpret_cast<T>(p);
}
void cocosAtlas(const char*,const char*);
void gameSprites();
int main(int argc, char** argv) {
    WNDCLASSW cls{}; cls.style=CS_OWNDC; cls.lpfnWndProc=DefWindowProcW;
    cls.hInstance=GetModuleHandleW(nullptr); cls.lpszClassName=L"SeraphiumAtlas";
    CHECK(RegisterClassW(&cls));
    auto window=CreateWindowW(cls.lpszClassName,L"atlas",WS_POPUP,0,0,128,128,nullptr,nullptr,cls.hInstance,nullptr);
    CHECK(window); auto dc=GetDC(window);
    PIXELFORMATDESCRIPTOR pf{}; pf.nSize=sizeof(pf); pf.nVersion=1;
    pf.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
    pf.iPixelType=PFD_TYPE_RGBA; pf.cColorBits=32;
    int format=ChoosePixelFormat(dc,&pf);
    if(!format || !SetPixelFormat(dc,format,&pf)) return 77;
    auto context=wglCreateContext(dc);
    if(!context || !wglMakeCurrent(dc,context)) return 77;
    auto create=reinterpret_cast<HGLRC(WINAPI*)(HDC,HGLRC,const int*)>(wglGetProcAddress("wglCreateContextAttribsARB"));
    if(reinterpret_cast<uintptr_t>(create)<=3 || reinterpret_cast<intptr_t>(create)==-1) return 77;
    int attributes[]={0x2091,3,0x2092,3,0x9126,2,0};
    auto modern=create(dc,nullptr,attributes); if(!modern) return 77;
    wglMakeCurrent(nullptr,nullptr); wglDeleteContext(context); context=modern;
    CHECK(wglMakeCurrent(dc,context));
    std::printf("GPU %s / GL %s\n",glGetString(GL_RENDERER),glGetString(GL_VERSION));
    auto gen=proc<void(APIENTRY*)(GLsizei,GLuint*)>("glGenBuffers");
    auto bind=proc<void(APIENTRY*)(GLenum,GLuint)>("glBindBuffer");
    auto data=proc<void(APIENTRY*)(GLenum,ptrdiff_t,const void*,GLenum)>("glBufferData");
    auto sub=proc<void(APIENTRY*)(GLenum,ptrdiff_t,ptrdiff_t,const void*)>("glBufferSubData");
    auto map=proc<void*(APIENTRY*)(GLenum,ptrdiff_t,ptrdiff_t,GLbitfield)>("glMapBufferRange");
    auto unmap=proc<GLboolean(APIENTRY*)(GLenum)>("glUnmapBuffer");
    realUnmap=unmap;
    auto shader=proc<GLuint(APIENTRY*)(GLenum)>("glCreateShader");
    auto source=proc<void(APIENTRY*)(GLuint,GLsizei,const char*const*,const GLint*)>("glShaderSource");
    auto compile=proc<void(APIENTRY*)(GLuint)>("glCompileShader");
    auto program=proc<GLuint(APIENTRY*)()>("glCreateProgram");
    auto attach=proc<void(APIENTRY*)(GLuint,GLuint)>("glAttachShader");
    auto link=proc<void(APIENTRY*)(GLuint)>("glLinkProgram");
    auto use=proc<void(APIENTRY*)(GLuint)>("glUseProgram");
    auto attr=proc<void(APIENTRY*)(GLuint,GLint,GLenum,GLboolean,GLsizei,const void*)>("glVertexAttribPointer");
    auto enable=proc<void(APIENTRY*)(GLuint)>("glEnableVertexAttribArray");
    auto read=proc<void(APIENTRY*)(GLenum,ptrdiff_t,ptrdiff_t,void*)>("glGetBufferSubData");
    auto get=proc<void(APIENTRY*)(GLenum,GLenum,GLint*)>("glGetBufferParameteriv");
    const char* vs="#version 330\nlayout(location=0) in vec4 p; void main(){gl_Position=p;}";
    const char* fs="#version 330\nout vec4 color; void main(){color=vec4(1,0,0,1);}";
    GLuint v=shader(0x8B31),f=shader(0x8B30); source(v,1,&vs,nullptr); compile(v); source(f,1,&fs,nullptr); compile(f);
    GLuint p=program(); attach(p,v); attach(p,f); link(p); use(p);
    if(argc>1 && std::strcmp(argv[1],"sprites")==0) { gameSprites();wglMakeCurrent(nullptr,nullptr);wglDeleteContext(context);ReleaseDC(window,dc);DestroyWindow(window);return 0; }
    GLuint buffer=0; gen(1,&buffer); bind(0x8892,buffer);
    enable(0); attr(0,4,GL_FLOAT,GL_FALSE,16,nullptr);
    glViewport(0,0,128,128);
    // Unaligned partial updates must preserve every byte outside their range.
    std::vector<uint8_t> expected(1048576,0x5a), input(300001), actual(expected.size());
    for(size_t i=0;i<input.size();++i) input[i]=static_cast<uint8_t>(i*31);
    data(0x8892,expected.size(),expected.data(),0x88E8);
    CHECK(sf_stream_upload(input.data(),12345,input.size(),map,unmap)==1);
    std::copy(input.begin(),input.end(),expected.begin()+12345);
    read(0x8892,0,actual.size(),actual.data()); CHECK(actual==expected);
    GLint integer=0; get(0x8892,0x88BC,&integer); CHECK(integer==0);
    glGetIntegerv(0x8894,&integer); CHECK(GLuint(integer)==buffer);
    glGetIntegerv(0x8B8D,&integer); CHECK(GLuint(integer)==p);
    // Compare real rasterized output from sub-data and the Rust upload backend.
    std::vector<float> grid(128*128*4);
    for(int y=0;y<128;++y) for(int x=0;x<128;++x) {
        auto i=(y*128+x)*4; grid[i]=-1.f+(x+.5f)/64.f;
        grid[i+1]=-1.f+(y+.5f)/64.f; grid[i+2]=0; grid[i+3]=1;
    }
    const auto gridBytes=grid.size()*sizeof(float);
    std::vector<uint8_t> baselinePixels(128*128*4),streamPixels(baselinePixels.size());
    data(0x8892,gridBytes,nullptr,0x88E8);
    sub(0x8892,0,gridBytes,grid.data()); glClear(GL_COLOR_BUFFER_BIT);
    glDrawArrays(GL_POINTS,0,128*128); glReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,baselinePixels.data());
    CHECK(sf_stream_upload(reinterpret_cast<const uint8_t*>(grid.data()),0,gridBytes,map,unmap)==1);
    glClear(GL_COLOR_BUFFER_BIT); glDrawArrays(GL_POINTS,0,128*128);
    glReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,streamPixels.data()); CHECK(streamPixels==baselinePixels);
    size_t red=0; for(size_t i=0;i<streamPixels.size();i+=4) if(streamPixels[i]>200) ++red;
    CHECK(red>10000); CHECK(glGetError()==GL_NO_ERROR);
    glEnable(0xffff);
    CHECK(sf_stream_upload(reinterpret_cast<const uint8_t*>(grid.data()),0,gridBytes,map,unmap)==1);
    CHECK(glGetError()==GL_INVALID_ENUM); CHECK(glGetError()==GL_NO_ERROR);
    CHECK(sf_stream_upload(reinterpret_cast<const uint8_t*>(grid.data()),0,gridBytes,failMap,unmap)==0);
    CHECK(sf_stream_upload(reinterpret_cast<const uint8_t*>(grid.data()),0,gridBytes,map,reportLostContents)==2);
    get(0x8892,0x88BC,&integer); CHECK(integer==0);
    std::vector<uint8_t> complete(196608),completeRead(complete.size());
    for(size_t i=0;i<complete.size();++i)complete[i]=static_cast<uint8_t>(i*37);
    data(0x8892,complete.size(),nullptr,0x88E4);
    glEnable(0xffff);
    CHECK(sf_stream_replace(complete.data(),complete.size(),map,unmap)==1);
    CHECK(glGetError()==GL_INVALID_ENUM);
    read(0x8892,0,completeRead.size(),completeRead.data());CHECK(completeRead==complete);
    get(0x8892,0x8764,&integer);CHECK(integer==int(complete.size()));
    get(0x8892,0x8765,&integer);CHECK(integer==0x88E4);
    get(0x8892,0x88BC,&integer);CHECK(integer==0);
    glGetIntegerv(0x8894,&integer);CHECK(GLuint(integer)==buffer);
    CHECK(glGetError()==GL_NO_ERROR);
    std::puts("Rust atlas backend passed: partial-byte preservation, pixels, bindings, mapping and existing GL errors");
    if(argc==4 && std::strcmp(argv[1],"cocos")==0) {
        cocosAtlas(argv[2],argv[3]);
        wglMakeCurrent(nullptr,nullptr); wglDeleteContext(context); ReleaseDC(window,dc); DestroyWindow(window);
        return 0;
    }
    if(argc==1) {
        wglMakeCurrent(nullptr,nullptr); wglDeleteContext(context); ReleaseDC(window,dc); DestroyWindow(window);
        return 0;
    }
    for (int vertices : {16384,32768,131072}) {
        std::vector<float> bytes(vertices*4,2.f);
        const auto size=static_cast<ptrdiff_t>(bytes.size()*sizeof(float));
        for(int partial=0;partial<2;++partial) {
            std::vector<double> trials[2];
            for(int trial=0;trial<9;++trial) for(int order=0;order<2;++order) {
                int strategy=(trial+order)%2;
                data(0x8892,partial ? size*2 : size,nullptr,0x88E8);
                glFinish(); auto begin=std::chrono::steady_clock::now();
                for(int i=0;i<100;++i) {
                    bytes[0]=i&1 ? 2.f:3.f;
                    if(strategy==0) sub(0x8892,0,size,bytes.data());
                    else {
                        GLint bound=0,storage=0,mapped=0;
                        glGetIntegerv(0x8894,&bound); get(0x8892,0x8764,&storage); get(0x8892,0x88BC,&mapped);
                        CHECK(GLuint(bound)==buffer && storage>=size && !mapped);
                        CHECK(sf_stream_upload(reinterpret_cast<const uint8_t*>(bytes.data()),0,size,map,unmap)==1);
                    }
                    glDrawArrays(GL_POINTS,0,vertices);
                }
                glFinish();
                trials[strategy].push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count()/100);
                CHECK(glGetError()==GL_NO_ERROR);
            }
            for(auto& values:trials) std::sort(values.begin(),values.end());
            std::printf("%td bytes partial %d Cocos-style %.2f us Rust %.2f us ratio %.3f\n",size,partial,trials[0][4],trials[1][4],trials[1][4]/trials[0][4]);
        }
    }    wglMakeCurrent(nullptr,nullptr); wglDeleteContext(context); ReleaseDC(window,dc); DestroyWindow(window);
}
