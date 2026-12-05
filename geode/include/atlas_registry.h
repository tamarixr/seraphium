#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
namespace seraphium {
// Tokens are identities only; the registry never dereferences an atlas pointer.
class AtlasRegistry {
    struct Entry {const void* atlas=nullptr;uint64_t id=0;uint32_t vbo=0,ebo=0;};
    std::array<Entry,64> entries{};
    uint64_t next=1;
    void (*forget)(uint64_t);
    void remove(Entry& e) {if(e.id)forget(e.id);e={};}
public:
    explicit AtlasRegistry(void (*release)(uint64_t)):forget(release){}
    uint64_t get(const void* atlas,uint32_t vbo,uint32_t ebo) {
        if(!atlas || !vbo || !ebo)return 0;
        auto& e=entries[(reinterpret_cast<uintptr_t>(atlas)>>4)%entries.size()];
        if(e.atlas!=atlas || e.vbo!=vbo || e.ebo!=ebo){remove(e);if(!next)return 0;e={atlas,next++,vbo,ebo};}
        return e.id;
    }
    void invalidate(const void* atlas) {
        for(auto& e:entries)if(e.atlas==atlas)remove(e);
    }
    void deleted(int32_t count,const uint32_t* buffers) {
        if(count<=0 || !buffers)return;
        for(auto& e:entries)if(e.id)for(int32_t i=0;i<count;++i)
            if(e.vbo==buffers[i] || e.ebo==buffers[i]){remove(e);break;}
    }
    void clear(){for(auto& e:entries)remove(e);}
};
}
