#pragma once
#include <vector>
#include <unordered_map>
#include <cstddef>
namespace seraphium {
inline bool triggerRemapEligible(int objectID) noexcept {
    return objectID==901 || objectID==1007 || objectID==1049 || objectID==1268;
}
// GD 2.2091 applies every key except the final sentinel. No remap table may
// be dropped based on its contents except a genuinely empty table.
inline bool compactRemapKeys(const std::vector<int>& keys,
    const std::vector<std::unordered_map<int,int>>& tables,std::vector<int>& compact) {
    if(keys.size()<4 || keys.size()>4096)return false;
    if(keys.front()<0 || size_t(keys.front())>=tables.size() || !tables[keys.front()].empty())return false;
    bool empty=false;
    for(size_t i=0;i+1<keys.size();++i) {
        if(keys[i]<0 || size_t(keys[i])>=tables.size())return false;
        empty|=tables[keys[i]].empty();
    }
    if(!empty)return false;
    compact.clear();compact.reserve(keys.size());
    for(size_t i=0;i+1<keys.size();++i)if(!tables[keys[i]].empty())compact.push_back(keys[i]);
    compact.push_back(keys.back());
    return true;
}
void configureTriggerRemaps(bool active) noexcept;
}
