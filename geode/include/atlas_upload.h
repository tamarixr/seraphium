#pragma once
#include "seraphium.h"
#ifdef _WIN32
#define SF_ATLAS_CALL __stdcall
#else
#define SF_ATLAS_CALL
#endif
namespace seraphium {
struct AtlasView {
    const uint8_t* vertices;
    uint64_t capacity_bytes;
    uint32_t buffer;
};
struct AtlasUploadApi {
    void (SF_ATLAS_CALL *get_integer)(uint32_t,int32_t*);
    void (SF_ATLAS_CALL *get_buffer)(uint32_t,uint32_t,int32_t*);
    void (SF_ATLAS_CALL *buffer_data)(uint32_t,intptr_t,const void*,uint32_t);
    void (SF_ATLAS_CALL *original)(uint32_t,intptr_t,intptr_t,const void*);
    SfMapRange map;
    SfUnmap unmap;
};
enum class AtlasUploadResult { Forwarded, Uploaded, MapFailed, ContentsLost };

inline AtlasUploadResult dispatchAtlasUpload(const AtlasView& atlas,const AtlasUploadApi& api,
    uint32_t target,intptr_t offset,intptr_t bytes,const void* input) {
    auto forward=[&]{api.original(target,offset,bytes,input);return AtlasUploadResult::Forwarded;};
    if(target!=0x8892 || bytes<192000 || bytes>67108864 || offset<0 || !input || !atlas.vertices
        || (bytes<262144 && (offset!=0 || uint64_t(bytes)!=atlas.capacity_bytes))
        || uint64_t(offset)+uint64_t(bytes)>atlas.capacity_bytes
        || uint64_t(offset)+uint64_t(bytes)>134217728
        || reinterpret_cast<uintptr_t>(input)!=reinterpret_cast<uintptr_t>(atlas.vertices)+uint64_t(offset)) return forward();
    int32_t bound=0,storage=0,mapped=0;
    api.get_integer(0x8894,&bound);
    api.get_buffer(target,0x8764,&storage);
    api.get_buffer(target,0x88BC,&mapped);
    if(uint32_t(bound)!=atlas.buffer || mapped || storage<0
        || uint64_t(offset)+uint64_t(bytes)>uint64_t(storage)) return forward();
    if(bytes<262144 && bytes!=storage) return forward();
    const bool complete=bytes<262144 && offset==0 && uint64_t(bytes)==atlas.capacity_bytes && bytes==storage;
    const auto status=complete
        ? sf_stream_replace(static_cast<const uint8_t*>(input),bytes,api.map,api.unmap)
        : sf_stream_upload(static_cast<const uint8_t*>(input),offset,bytes,api.map,api.unmap);
    if(status==1) return AtlasUploadResult::Uploaded;
    if(status==2) api.buffer_data(target,static_cast<intptr_t>(atlas.capacity_bytes),atlas.vertices,0x88E8);
    api.original(target,offset,bytes,input);
    return status==2 ? AtlasUploadResult::ContentsLost : AtlasUploadResult::MapFailed;
}
}
#undef SF_ATLAS_CALL
