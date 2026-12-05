#include <windows.h>
#include <gl/GL.h>
#include "seraphium.h"
#include <vector>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <algorithm>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"sprite GPU check failed: %d\n",__LINE__);std::exit(1);}}while(0)
template<class T> static T glproc(const char* name){auto p=wglGetProcAddress(name);CHECK(uintptr_t(p)>3 && intptr_t(p)!=-1);return reinterpret_cast<T>(p);}
namespace {
struct Vertex{float x,y,z;unsigned char rgba[4];float u,v;};
struct Quad{Vertex tl,bl,tr,br;};
static_assert(sizeof(Quad)==96 && sizeof(SfAtlasDraw)==48);
}
void gameSprites() {
    auto gen=glproc<void(APIENTRY*)(GLsizei,GLuint*)>("glGenBuffers");
    auto bind=glproc<void(APIENTRY*)(GLenum,GLuint)>("glBindBuffer");
    auto data=glproc<void(APIENTRY*)(GLenum,intptr_t,const void*,GLenum)>("glBufferData");
    auto sub=glproc<void(APIENTRY*)(GLenum,intptr_t,intptr_t,const void*)>("glBufferSubData");
    auto read=glproc<void(APIENTRY*)(GLenum,intptr_t,intptr_t,void*)>("glGetBufferSubData");
    auto attr=glproc<void(APIENTRY*)(GLuint,GLint,GLenum,GLboolean,GLsizei,const void*)>("glVertexAttribPointer");
    auto enable=glproc<void(APIENTRY*)(GLuint)>("glEnableVertexAttribArray");
    auto shader=glproc<GLuint(APIENTRY*)(GLenum)>("glCreateShader");
    auto source=glproc<void(APIENTRY*)(GLuint,GLsizei,const char*const*,const GLint*)>("glShaderSource");
    auto compile=glproc<void(APIENTRY*)(GLuint)>("glCompileShader");
    auto program=glproc<GLuint(APIENTRY*)()>("glCreateProgram");
    auto attach=glproc<void(APIENTRY*)(GLuint,GLuint)>("glAttachShader");
    auto link=glproc<void(APIENTRY*)(GLuint)>("glLinkProgram");
    auto use=glproc<void(APIENTRY*)(GLuint)>("glUseProgram");
    auto getProgram=glproc<void(APIENTRY*)(GLuint,GLenum,GLint*)>("glGetProgramiv");
    const char* vs="#version 330\nlayout(location=0)in vec3 p;layout(location=1)in vec4 c;layout(location=2)in vec2 uv;out vec4 color;out vec2 tex;void main(){gl_Position=vec4(p,1);color=c;tex=uv;}";
    const char* fs="#version 330\nin vec4 color;in vec2 tex;uniform sampler2D image;out vec4 result;void main(){result=texture(image,tex)*color;}";
    auto v=shader(0x8B31),f=shader(0x8B30);source(v,1,&vs,nullptr);source(f,1,&fs,nullptr);compile(v);compile(f);
    auto p=program();attach(p,v);attach(p,f);link(p);GLint linked=0;getProgram(p,0x8B82,&linked);CHECK(linked);use(p);
    GLuint texture=0;glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);
    unsigned char tex[]={255,60,30,200,30,255,90,128,60,90,255,255,255,255,255,40};
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,2,2,0,GL_RGBA,GL_UNSIGNED_BYTE,tex);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glViewport(0,0,128,128);glClearColor(.02f,.03f,.04f,1.f);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    GLuint buffers[2];gen(2,buffers);std::vector<Quad> quads(4096);
    std::vector<uint16_t> indices(quads.size()*6);
    for(unsigned i=0;i<quads.size();++i){
        float x=-.95f+(i%32)*.06f,y=-.95f+((i/32)%32)*.06f;
        quads[i]={{x,y+.05f,0,{255,180,210,120},0,1},{x,y,0,{180,255,210,180},0,0},{x+.05f,y+.05f,0,{210,180,255,220},1,1},{x+.05f,y,0,{255,255,255,255},1,0}};
        unsigned offset=i*4;uint16_t seq[]={uint16_t(offset),uint16_t(offset+1),uint16_t(offset+2),uint16_t(offset+3),uint16_t(offset+2),uint16_t(offset+1)};
        std::memcpy(indices.data()+i*6,seq,12);
    }
    auto reset=[&]{bind(0x8892,buffers[0]);data(0x8892,quads.size()*96,quads.data(),0x88E8);bind(0x8893,buffers[1]);data(0x8893,indices.size()*2,indices.data(),0x88E4);bind(0x8892,0);bind(0x8893,0);};
    auto original=[&](unsigned count,unsigned start,bool dirty){
        bind(0x8892,buffers[0]);if(dirty)sub(0x8892,start*96,count*96,quads.data()+start);
        enable(0);enable(1);enable(2);attr(0,3,GL_FLOAT,0,24,nullptr);attr(1,4,GL_UNSIGNED_BYTE,1,24,reinterpret_cast<void*>(12));attr(2,2,GL_FLOAT,0,24,reinterpret_cast<void*>(16));
        bind(0x8893,buffers[1]);glDrawElements(GL_TRIANGLES,count*6,GL_UNSIGNED_SHORT,reinterpret_cast<void*>(uintptr_t(start)*12));bind(0x8892,0);bind(0x8893,0);
    };
    reset();CHECK(sf_game_renderer_ready());std::vector<unsigned char> baseline(128*128*4),rust(baseline.size()),beforeBytes(quads.size()*96),afterBytes(beforeBytes.size());
    for(unsigned test=0;test<6;++test){
        const unsigned start=test==1?100:0,count=test==1?2000:4096;const bool dirty=test!=2;
        sf_game_forget_atlas(100);reset();
        if(test==3){glEnable(GL_SCISSOR_TEST);glScissor(17,21,80,70);}else glDisable(GL_SCISSOR_TEST);
        if(test==4)glBlendFunc(GL_ONE,GL_ONE);else glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        if(test==5){glEnable(GL_DEPTH_TEST);glClear(GL_DEPTH_BUFFER_BIT);}else glDisable(GL_DEPTH_TEST);
        quads[start].tl.x+=.004f;
        glClear(GL_COLOR_BUFFER_BIT);original(count,start,dirty);glReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,baseline.data());
        size_t visible=0;for(size_t px=0;px<baseline.size();px+=4)if(baseline[px]>20 || baseline[px+1]>20 || baseline[px+2]>20)++visible;CHECK(visible>1000);
        bind(0x8892,buffers[0]);read(0x8892,0,beforeBytes.size(),beforeBytes.data());bind(0x8892,0);
        // Restore the earlier CPU value in the VBO so both paths see the same dirty update.
        quads[start].tl.x-=.004f;reset();quads[start].tl.x+=.004f;
        if(test==5)glClear(GL_DEPTH_BUFFER_BIT);
        glClear(GL_COLOR_BUFFER_BIT);
        SfAtlasDraw d{reinterpret_cast<const uint8_t*>(quads.data()),quads.size()*96,100,buffers[0],buffers[1],count,start,uint8_t(dirty),{}};
        CHECK(sf_game_draw_atlas(&d)==1);
        glReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,rust.data());CHECK(baseline==rust);
        bind(0x8892,buffers[0]);read(0x8892,0,afterBytes.size(),afterBytes.data());bind(0x8892,0);CHECK(beforeBytes==afterBytes);
        GLint bound=-1;glGetIntegerv(0x8894,&bound);CHECK(bound==0);glGetIntegerv(0x8895,&bound);CHECK(bound==0);glGetIntegerv(0x8B8D,&bound);CHECK(GLuint(bound)==p);
        CHECK(glGetError()==GL_NO_ERROR);
    }
    glDisable(GL_DEPTH_TEST);glDisable(GL_SCISSOR_TEST);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(uint64_t id=1;id<=130;++id){SfAtlasDraw d{reinterpret_cast<const uint8_t*>(quads.data()),quads.size()*96,id,buffers[0],buffers[1],1,0,0,{}};CHECK(sf_game_draw_atlas(&d)==1);}
    SfAtlasDraw invalid{reinterpret_cast<const uint8_t*>(quads.data()),quads.size()*96,100,buffers[0],buffers[1],4096,1,1,{}};
    CHECK(sf_game_draw_atlas(&invalid)==0);CHECK(sf_game_draw_atlas(nullptr)==0);
    invalid.start=0;invalid.capacity_bytes=quads.size()*96-96;CHECK(sf_game_draw_atlas(&invalid)==0);
    SfAtlasDraw storageMismatch{reinterpret_cast<const uint8_t*>(quads.data()),quads.size()*96-96,80001,buffers[0],buffers[1],1,0,1,{}};
    CHECK(sf_game_draw_atlas(&storageMismatch)==0);
    GLuint shortIndex=0;gen(1,&shortIndex);bind(0x8893,shortIndex);data(0x8893,12,indices.data(),0x88E4);bind(0x8893,0);
    storageMismatch.capacity_bytes=quads.size()*96;storageMismatch.index_buffer=shortIndex;
    CHECK(sf_game_draw_atlas(&storageMismatch)==0);
    storageMismatch.index_buffer=buffers[1];
    auto map=glproc<SfMapRange>("glMapBufferRange");auto unmap=glproc<SfUnmap>("glUnmapBuffer");
    bind(0x8892,buffers[0]);CHECK(map(0x8892,0,96,1));
    CHECK(sf_game_draw_atlas(&storageMismatch)==0);CHECK(unmap(0x8892));bind(0x8892,0);
    bind(0x8893,buffers[1]);CHECK(map(0x8893,0,12,1));
    CHECK(sf_game_draw_atlas(&storageMismatch)==0);CHECK(unmap(0x8893));bind(0x8893,0);
    CHECK(sf_game_draw_atlas(&storageMismatch)==1);
    glEnable(0xffff);CHECK(sf_game_draw_atlas(&storageMismatch)==1);CHECK(glGetError()==GL_INVALID_ENUM);CHECK(glGetError()==GL_NO_ERROR);
    sf_game_forget_atlas(80001);    const auto* quad=reinterpret_cast<const uint8_t*>(quads.data());
    glClear(GL_COLOR_BUFFER_BIT);bind(0x8892,0);attr(0,3,GL_FLOAT,0,24,quad);attr(1,4,GL_UNSIGNED_BYTE,1,24,quad+12);attr(2,2,GL_FLOAT,0,24,quad+16);glDrawArrays(GL_TRIANGLE_STRIP,0,4);glReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,baseline.data());
    glClear(GL_COLOR_BUFFER_BIT);CHECK(sf_game_draw_sprite(quad)==1);glReadPixels(0,0,128,128,GL_RGBA,GL_UNSIGNED_BYTE,rust.data());CHECK(baseline==rust);
    CHECK(sf_game_draw_sprite(nullptr)==0);glEnable(0xffff);CHECK(sf_game_draw_sprite(quad)==1);CHECK(glGetError()==GL_INVALID_ENUM);CHECK(glGetError()==GL_NO_ERROR);
    for(bool dirty:{false,true}){
        std::vector<double> times[2];
        for(unsigned trial=0;trial<9;++trial)for(unsigned order=0;order<2;++order){
            unsigned mode=(trial+order)%2;SfAtlasDraw d{reinterpret_cast<const uint8_t*>(quads.data()),quads.size()*96,900,buffers[0],buffers[1],4096,0,uint8_t(dirty),{}};
            for(unsigned w=0;w<128;++w){if(mode)CHECK(sf_game_draw_atlas(&d)==1);else original(4096,0,dirty);}
            glFinish();auto begin=std::chrono::steady_clock::now();
            for(unsigned n=0;n<1000;++n){quads[0].tl.x+=(n&1)?.0001f:-.0001f;if(mode)CHECK(sf_game_draw_atlas(&d)==1);else original(4096,0,dirty);}
            glFinish();times[mode].push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count()/1000);
        }
        for(unsigned i=0;i<9;++i)std::printf("SPRITE_TRIAL,%u,%u,%.4f,%.4f\n",unsigned(dirty),i,times[0][i],times[1][i]);
        for(auto& t:times)std::sort(t.begin(),t.end());std::printf("Atlas submission dirty %u original %.2f us Rust %.2f us ratio %.3f\n",unsigned(dirty),times[0][4],times[1][4],times[1][4]/times[0][4]);
    }
    std::vector<double> singleTimes[2];
    for(unsigned trial=0;trial<9;++trial)for(unsigned order=0;order<2;++order){
        const unsigned mode=(trial+order)%2;
        auto frame=[&]{if(mode)CHECK(sf_game_draw_sprite(quad)==1);else{attr(0,3,GL_FLOAT,0,24,quad);attr(1,4,GL_UNSIGNED_BYTE,1,24,quad+12);attr(2,2,GL_FLOAT,0,24,quad+16);glDrawArrays(GL_TRIANGLE_STRIP,0,4);}};
        for(unsigned w=0;w<128;++w)frame();glFinish();const auto begin=std::chrono::steady_clock::now();
        for(unsigned n=0;n<1000;++n)frame();glFinish();singleTimes[mode].push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count()/1000);
    }
    for(unsigned trial=0;trial<9;++trial)std::printf("SINGLE_TRIAL,%u,%.4f,%.4f\n",trial,singleTimes[0][trial],singleTimes[1][trial]);
    for(auto& t:singleTimes)std::sort(t.begin(),t.end());
    std::printf("Single sprite original %.2f us Rust %.2f us ratio %.3f\n",singleTimes[0][4],singleTimes[1][4],singleTimes[1][4]/singleTimes[0][4]);    sf_game_renderer_release();CHECK(sf_game_renderer_ready());CHECK(glGetError()==GL_NO_ERROR);
    std::puts("Rust game sprite GPU checks passed: textured color/alpha, offsets, clean/dirty data, blend/scissor/depth, 130 lifetimes, fallback bounds, single quads and GL errors");
}
