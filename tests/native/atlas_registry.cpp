#include "atlas_registry.h"
#include <vector>
#include <cstdio>
#include <cstdlib>
static std::vector<uint64_t> released;
static void forget(uint64_t id){released.push_back(id);}
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"atlas lifetime failure %d\n",__LINE__);return 1;}}while(0)
int main(){
    seraphium::AtlasRegistry registry(forget);
    auto a=reinterpret_cast<const void*>(0x1000),b=reinterpret_cast<const void*>(0x1010),collision=reinterpret_cast<const void*>(0x1400);
    auto first=registry.get(a,11,12);CHECK(first && registry.get(a,11,12)==first && released.empty());
    auto other=registry.get(b,21,22);CHECK(other!=first);
    uint32_t unrelated=99;registry.deleted(1,&unrelated);CHECK(released.empty());
    uint32_t vbo=11;registry.deleted(1,&vbo);CHECK(released.size()==1 && released[0]==first);
    auto reused=registry.get(a,11,12);CHECK(reused>other && reused!=first);
    registry.invalidate(a);CHECK(released.back()==reused);
    auto afterResize=registry.get(a,31,32);CHECK(afterResize>reused);
    auto evicted=registry.get(collision,41,42);CHECK(evicted>afterResize && released.back()==afterResize);
    uint32_t ebo=22;registry.deleted(1,&ebo);CHECK(released.back()==other);
    registry.deleted(-1,nullptr);CHECK(registry.get(nullptr,1,2)==0);
    registry.clear();CHECK(released.back()==evicted);
    auto newSession=registry.get(collision,41,42);CHECK(newSession>evicted);
    registry.clear();CHECK(released.back()==newSession);
    std::puts("Atlas registry passed: deletion before reuse, EBO lifetime, resize, eviction, bounded clear and monotonic IDs");
}
