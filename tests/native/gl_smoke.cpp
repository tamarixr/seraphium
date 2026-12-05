#include <windows.h>
#include <gl/GL.h>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <vector>
#include "seraphium.h"
#define CHECK(value) do { if (!(value)) { std::fprintf(stderr,"GL check failed: line %d\n",__LINE__); std::abort(); } } while (0)
using BindVertexArray = void (APIENTRY*)(GLuint);
using GenVertexArrays = void (APIENTRY*)(GLsizei, GLuint*);
using BindBuffer = void (APIENTRY*)(GLenum, GLuint);
using GenBuffers = void (APIENTRY*)(GLsizei, GLuint*);
using ActiveTexture = void (APIENTRY*)(GLenum);
using BindSampler = void (APIENTRY*)(GLuint, GLuint);
using GenSamplers = void (APIENTRY*)(GLsizei, GLuint*);
using BlendFuncSeparate = void (APIENTRY*)(GLenum, GLenum, GLenum, GLenum);
using CreateContext = HGLRC (WINAPI*)(HDC, HGLRC, int const*);
using BindFramebuffer = void (APIENTRY*)(GLenum, GLuint);
using GenFramebuffers = void (APIENTRY*)(GLsizei, GLuint*);
using BlendFuncSeparatei = void (APIENTRY*)(GLuint, GLenum, GLenum, GLenum, GLenum);
using GetIntegeri = void (APIENTRY*)(GLenum, GLuint, GLint*);

int main(int argc, char** argv) {
    const bool compat = argc > 1 && std::strcmp(argv[1],"compat") == 0;
    const bool indexed = argc > 1 && std::strcmp(argv[1],"indexed") == 0;
    WNDCLASSW cls{}; cls.style = CS_OWNDC; cls.lpfnWndProc = DefWindowProcW;
    cls.hInstance = GetModuleHandleW(nullptr); cls.lpszClassName = L"SeraphiumGLSmoke";
    CHECK(RegisterClassW(&cls));
    auto* window = CreateWindowW(cls.lpszClassName,L"Seraphium GL test",WS_POPUP,
        0,0,1280,720,nullptr,nullptr,cls.hInstance,nullptr);
    CHECK(window);
    auto dc = GetDC(window);
    PIXELFORMATDESCRIPTOR format{}; format.nSize = sizeof(format); format.nVersion = 1;
    format.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    format.iPixelType = PFD_TYPE_RGBA; format.cColorBits = 32; format.cAlphaBits = 8;
    const auto pixelFormat = ChoosePixelFormat(dc,&format);
    if (!pixelFormat || !SetPixelFormat(dc,pixelFormat,&format)) {
        std::puts("SKIP: no OpenGL window pixel format");
        ReleaseDC(window,dc); DestroyWindow(window); return 77;
    }
    auto context = wglCreateContext(dc);
    if (!context || !wglMakeCurrent(dc,context)) {
        std::puts("SKIP: no usable native OpenGL context");
        if (context) wglDeleteContext(context);
        ReleaseDC(window,dc); DestroyWindow(window); return 77;
    }
    bool requestedContext = false;
    auto create = reinterpret_cast<CreateContext>(wglGetProcAddress("wglCreateContextAttribsARB"));
    if (reinterpret_cast<std::uintptr_t>(create) > 3 && reinterpret_cast<std::intptr_t>(create) != -1) {
        const int attrs[] = {0x2091,indexed ? 4 : 3,0x2092,indexed ? 0 : 3,0x9126,compat ? 2 : 1,0};
        if (auto modern = create(dc,nullptr,attrs)) {
            wglMakeCurrent(nullptr,nullptr); wglDeleteContext(context);
            context = modern; CHECK(wglMakeCurrent(dc,context));
            requestedContext = true;
        }
    }
    const auto* version = reinterpret_cast<char const*>(glGetString(GL_VERSION));
    int major=0,minor=0; if (version) std::sscanf(version,"%d.%d",&major,&minor);
    std::fprintf(stderr,"OpenGL: %s\n",version ? version : "unavailable");
    std::fprintf(stderr,"GPU: %s\n",reinterpret_cast<char const*>(glGetString(GL_RENDERER)));
    if (major < 3 || (major == 3 && minor < 3)) {
        std::puts("SKIP: this host has no OpenGL 3.3 driver");
        wglMakeCurrent(nullptr,nullptr); wglDeleteContext(context); ReleaseDC(window,dc); DestroyWindow(window);
        return 77;
    }
    if (indexed && major < 4) return 77;
    if (!requestedContext) {
        std::puts("SKIP: requested context profile is unavailable");
        wglMakeCurrent(nullptr,nullptr); wglDeleteContext(context); ReleaseDC(window,dc); DestroyWindow(window);
        return 77;
    }
    GLint profile=0; glGetIntegerv(0x9126,&profile); CHECK((profile & (compat ? 2 : 1)) != 0);
    auto genVao = reinterpret_cast<GenVertexArrays>(wglGetProcAddress("glGenVertexArrays"));
    auto bindVao = reinterpret_cast<BindVertexArray>(wglGetProcAddress("glBindVertexArray"));
    auto genBuffer = reinterpret_cast<GenBuffers>(wglGetProcAddress("glGenBuffers"));
    auto bindBuffer = reinterpret_cast<BindBuffer>(wglGetProcAddress("glBindBuffer"));
    auto activeTexture = reinterpret_cast<ActiveTexture>(wglGetProcAddress("glActiveTexture"));
    auto genSampler = reinterpret_cast<GenSamplers>(wglGetProcAddress("glGenSamplers"));
    auto bindSampler = reinterpret_cast<BindSampler>(wglGetProcAddress("glBindSampler"));
    auto blend = reinterpret_cast<BlendFuncSeparate>(wglGetProcAddress("glBlendFuncSeparate"));
    auto genFbo = reinterpret_cast<GenFramebuffers>(wglGetProcAddress("glGenFramebuffers"));
    auto bindFbo = reinterpret_cast<BindFramebuffer>(wglGetProcAddress("glBindFramebuffer"));
    auto blendi = reinterpret_cast<BlendFuncSeparatei>(wglGetProcAddress("glBlendFuncSeparatei"));
    auto geti = reinterpret_cast<GetIntegeri>(wglGetProcAddress("glGetIntegeri_v"));
    CHECK(genVao && bindVao && genBuffer && bindBuffer && activeTexture && genSampler && bindSampler && blend);
    glViewport(0,0,1280,720); glClearColor(.08f,.08f,.08f,1.f); glClear(GL_COLOR_BUFFER_BIT);
    GLuint vao=0,buffer=0,texture=0,sampler=0,fbo=0;
    genVao(1,&vao); bindVao(vao); genBuffer(1,&buffer); bindBuffer(0x8892,buffer);
    bindBuffer(0x8893,buffer); bindBuffer(0x88EC,buffer);
    CHECK(genFbo && bindFbo);
    genFbo(1,&fbo); bindFbo(0x8CA9,fbo);
    genSampler(1,&sampler); bindSampler(0,sampler);
    glGenTextures(1,&texture); activeTexture(0x84C0); glBindTexture(GL_TEXTURE_2D,texture);
    activeTexture(0x84C3);
    glViewport(13,17,321,234); glEnable(GL_SCISSOR_TEST); glScissor(3,4,50,60);
    glEnable(GL_DEPTH_TEST); glEnable(GL_CULL_FACE); glColorMask(GL_FALSE,GL_TRUE,GL_FALSE,GL_TRUE);
    blend(GL_ONE,GL_ZERO,GL_ZERO,GL_ONE);
    if (indexed) { CHECK(blendi && geti); blendi(1,GL_ZERO,GL_ONE,GL_ONE,GL_ZERO); }
    glPixelStorei(GL_UNPACK_ALIGNMENT,8); glPixelStorei(GL_UNPACK_ROW_LENGTH,7);
    CHECK(glGetError() == GL_NO_ERROR);
    sf_initialize(1,1,0,0); sf_menu_configure(1,0,1,0,0,1,1,0,0);
    CHECK(sf_menu_toggle() == 1);
    const auto frame = sf_menu_frame(1280,720,720.f/1080.f);
    if (frame.flags & 2) { auto error = sf_menu_error(); std::fprintf(stderr,"%s\n",error.bytes); }
    CHECK((frame.flags & 1) && !(frame.flags & 2) && frame.batches == 1);
    CHECK(glGetError() == GL_NO_ERROR);
    GLint integer=0,viewport[4]{}; GLboolean mask[4]{};
    glGetIntegerv(0x85B5,&integer); CHECK(integer == static_cast<GLint>(vao));
    glGetIntegerv(0x8894,&integer); CHECK(integer == static_cast<GLint>(buffer));
    glGetIntegerv(0x8895,&integer); CHECK(integer == static_cast<GLint>(buffer));
    glGetIntegerv(0x88EF,&integer); CHECK(integer == static_cast<GLint>(buffer));
    glGetIntegerv(0x8CA6,&integer); CHECK(integer == static_cast<GLint>(fbo));
    glGetIntegerv(0x8B8D,&integer); CHECK(integer == 0);
    glGetIntegerv(0x84E0,&integer); CHECK(integer == 0x84C3);
    activeTexture(0x84C0); glGetIntegerv(0x8069,&integer); CHECK(integer == static_cast<GLint>(texture));
    glGetIntegerv(0x8919,&integer); CHECK(integer == static_cast<GLint>(sampler));
    glGetIntegerv(GL_VIEWPORT,viewport); CHECK(viewport[0] == 13 && viewport[1] == 17 && viewport[2] == 321 && viewport[3] == 234);
    glGetBooleanv(GL_COLOR_WRITEMASK,mask); CHECK(!mask[0] && mask[1] && !mask[2] && mask[3]);
    CHECK(glIsEnabled(GL_DEPTH_TEST) && glIsEnabled(GL_CULL_FACE) && glIsEnabled(GL_SCISSOR_TEST));
    glGetIntegerv(GL_UNPACK_ALIGNMENT,&integer); CHECK(integer == 8);
    glGetIntegerv(GL_UNPACK_ROW_LENGTH,&integer); CHECK(integer == 7);
    glGetIntegerv(0x80C9,&integer); CHECK(integer == GL_ONE);
    glGetIntegerv(0x80CA,&integer); CHECK(integer == GL_ONE);
    if (indexed) {
        geti(0x80C9,1,&integer); CHECK(integer == GL_ZERO);
        geti(0x80C8,1,&integer); CHECK(integer == GL_ONE);
        geti(0x80CB,1,&integer); CHECK(integer == GL_ONE);
        geti(0x80CA,1,&integer); CHECK(integer == GL_ZERO);
    }
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    std::vector<unsigned char> image(1280*720*4);
    glReadBuffer(GL_BACK); glReadPixels(0,0,1280,720,0x80E1,GL_UNSIGNED_BYTE,image.data());
    CHECK(glGetError() == GL_NO_ERROR);
    std::size_t bright=0; for (std::size_t i=0;i<image.size();i+=4) if (image[i]>180) ++bright;
    CHECK(bright > 1500);
    BITMAPFILEHEADER file{}; file.bfType=0x4D42; file.bfOffBits=sizeof(file)+sizeof(BITMAPINFOHEADER);
    file.bfSize=file.bfOffBits+static_cast<DWORD>(image.size());
    BITMAPINFOHEADER info{}; info.biSize=sizeof(info); info.biWidth=1280; info.biHeight=720;
    info.biPlanes=1; info.biBitCount=32; info.biSizeImage=static_cast<DWORD>(image.size());
    FILE* output=nullptr; if (fopen_s(&output,"seraphium-menu.bmp","wb") == 0) {
        std::fwrite(&file,sizeof(file),1,output); std::fwrite(&info,sizeof(info),1,output);
        std::fwrite(image.data(),image.size(),1,output); std::fclose(output);
    }
    CHECK(sf_menu_event(2,0,0) == 1); CHECK(sf_menu_event(3,0,0) == 1);
    const auto triggerChanged=sf_menu_frame(1280,720,720.f/1080.f);
    CHECK(triggerChanged.changed==64 && (triggerChanged.preferences&64)!=0);
    CHECK(sf_menu_event(2,0,0) == 1); CHECK(sf_menu_event(3,0,0) == 1);
    const auto spriteChanged=sf_menu_frame(1280,720,720.f/1080.f);
    CHECK(spriteChanged.changed==32 && (spriteChanged.preferences&32)!=0);
    CHECK(sf_menu_event(2,0,0) == 1); CHECK(sf_menu_event(3,0,0) == 1);
    const auto geometryChanged=sf_menu_frame(1280,720,720.f/1080.f);
    CHECK(geometryChanged.changed==16 && (geometryChanged.preferences&16)==0 && geometryChanged.batches==1);
    for(int step=0;step<3;++step)CHECK(sf_menu_event(1,0,0)==1);
    CHECK(sf_menu_event(3,0,0)==1);
    const auto changed=sf_menu_frame(1280,720,720.f/1080.f);
    CHECK(changed.changed==1 && (changed.preferences&1)==0);
    sf_menu_event(4,0,0); CHECK(!sf_menu_is_open());
    CHECK(sf_menu_frame(0,0,1.f).batches == 0);
    if (!indexed) sf_menu_release();
    CHECK(glGetError() == GL_NO_ERROR);
    CHECK(wglMakeCurrent(nullptr,nullptr));
    CHECK(sf_menu_toggle() == 1);
    const auto unavailable = sf_menu_frame(1280,720,1.f);
    CHECK((unavailable.flags & 2) != 0 && !sf_menu_is_open());
    CHECK(sf_menu_error().bytes[0] != 0);
    CHECK(wglMakeCurrent(dc,context));
    CHECK(sf_menu_toggle() == 0);
    sf_menu_release();
    CHECK(glGetError() == GL_NO_ERROR);
    wglMakeCurrent(nullptr,nullptr); wglDeleteContext(context); ReleaseDC(window,dc); DestroyWindow(window);
    std::puts("GL menu pixels, settings, batching and state restoration passed");
}
