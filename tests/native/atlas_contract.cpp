#include "atlas_upload.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#define CHECK(v) do {if(!(v)){std::fprintf(stderr,"atlas contract failed: %d\n",__LINE__);std::exit(1);}}while(0)
namespace {
struct State {
    std::vector<uint8_t> source=std::vector<uint8_t>(1048576,0x33);
    std::vector<uint8_t> gpu=std::vector<uint8_t>(1048576,0x5a);
    int queries=0,maps=0,unmaps=0,forwards=0,rebuilds=0; uint32_t flags=0;
    int32_t bound=7,storage=1048576,mapped=0;
    bool map_fails=false,unmap_fails=false;
};
State* state;
void __stdcall integer(uint32_t name,int32_t* value){CHECK(name==0x8894);++state->queries;*value=state->bound;}
void __stdcall parameter(uint32_t target,uint32_t name,int32_t* value){CHECK(target==0x8892);++state->queries;*value=name==0x8764 ? state->storage:state->mapped;}
void* __stdcall map(uint32_t target,intptr_t offset,intptr_t size,uint32_t flags){
    CHECK(target==0x8892 && (flags==6 || (flags==10 && offset==0 && size==state->storage)) && offset>=0 && offset+size<=state->storage); state->flags=flags;
    ++state->maps;return state->map_fails?nullptr:state->gpu.data()+offset;
}
uint8_t __stdcall unmap(uint32_t target){CHECK(target==0x8892);++state->unmaps;return !state->unmap_fails;}
void __stdcall forward(uint32_t target,intptr_t offset,intptr_t size,const void* bytes){
    CHECK(target==0x8892 && offset>=0 && size>=0 && offset+size<=intptr_t(state->gpu.size()));
    ++state->forwards;std::memcpy(state->gpu.data()+offset,bytes,size);
}
void __stdcall rebuild(uint32_t target,intptr_t size,const void* bytes,uint32_t usage){
    CHECK(target==0x8892 && size==state->storage && usage==0x88E8);
    ++state->rebuilds;std::memcpy(state->gpu.data(),bytes,size);
}
}
int main(){
    using Result=seraphium::AtlasUploadResult;
    const seraphium::AtlasUploadApi api{integer,parameter,rebuild,forward,map,unmap};
    for(unsigned scenario=0;scenario<8;++scenario){
        State instance;state=&instance;
        seraphium::AtlasView view{state->source.data(),state->source.size(),7};
        intptr_t offset=12345,size=300001;
        if(scenario==1)size=128;
        if(scenario==2)view.vertices=nullptr;
        if(scenario==3)++view.buffer;
        if(scenario==4)state->mapped=1;
        if(scenario==5)state->storage=1;
        if(scenario==6)state->map_fails=true;
        if(scenario==7)state->unmap_fails=true;
        const auto result=seraphium::dispatchAtlasUpload(view,api,0x8892,offset,size,state->source.data()+offset);
        if(scenario==0){
            CHECK(result==Result::Uploaded && state->forwards==0 && state->maps==1 && state->unmaps==1);
            CHECK(std::all_of(state->gpu.begin(),state->gpu.begin()+offset,[](auto b){return b==0x5a;}));
            CHECK(std::all_of(state->gpu.begin()+offset+size,state->gpu.end(),[](auto b){return b==0x5a;}));
        }else{
            CHECK(state->forwards==1);
            CHECK(result==(scenario==6?Result::MapFailed:scenario==7?Result::ContentsLost:Result::Forwarded));
            CHECK(state->maps==(scenario>=6?1:0));CHECK(state->unmaps==(scenario==7?1:0));
            CHECK(state->rebuilds==(scenario==7?1:0));
            if(scenario<=2)CHECK(state->queries==0);
            if(scenario==7)CHECK(state->gpu==state->source);
        }
        CHECK(std::equal(state->source.begin()+offset,state->source.begin()+offset+size,state->gpu.begin()+offset));
    }
    for(unsigned scenario=0;scenario<7;++scenario){
        State instance;state=&instance;
        intptr_t size=196608,offset=scenario==2?96:0;
        state->storage=(scenario==1 || scenario==2 || scenario==3)?int32_t(size*2):int32_t(size);
        state->gpu.resize(state->storage);
        seraphium::AtlasView view{state->source.data(),uint64_t(scenario==1 || scenario==2?size*2:size),7};
        if(scenario==4)state->mapped=1;
        if(scenario==5)state->map_fails=true;
        if(scenario==6)state->unmap_fails=true;
        const auto result=seraphium::dispatchAtlasUpload(view,api,0x8892,offset,size,state->source.data()+offset);
        if(scenario==0)CHECK(result==Result::Uploaded && !state->forwards && state->flags==10);
        else{
            CHECK(state->forwards==1);
            CHECK(result==(scenario==5?Result::MapFailed:scenario==6?Result::ContentsLost:Result::Forwarded));
            CHECK(state->maps==(scenario>=5?1:0));CHECK(state->unmaps==(scenario==6?1:0));
            CHECK(state->rebuilds==(scenario==6?1:0));
            if(scenario==1 || scenario==2)CHECK(state->queries==0);
            if(scenario>=5)CHECK(state->flags==10);
        }
        CHECK(std::equal(state->source.begin()+offset,state->source.begin()+offset+size,state->gpu.begin()+offset));
        if(scenario==3)CHECK(state->gpu.back()==0x5a);
    }
    std::puts("atlas adapter: partial-range and whole-storage selection, byte preservation, guarded forwarding and both recovery paths passed");
}
