#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include "trigger_remaps.h"
#include <atomic>
using namespace geode::prelude;
namespace {
std::atomic_bool enabled{false};
bool quarantined=false;
}
void seraphium::configureTriggerRemaps(bool active) noexcept {
    try {
        const auto address=geode::addresser::getNonVirtual(&GJBaseGameLayer::applyRemap);
        for(auto* mod:Loader::get()->getAllMods())if(mod!=Mod::get())for(auto* hook:mod->getHooks())
            if(hook->getAddress()==address)quarantined=true;
        enabled.store(active&&!quarantined,std::memory_order_relaxed);
    } catch(...) { enabled=false;quarantined=true; }
}
class $modify(SeraphiumTriggerRemaps,GJBaseGameLayer) {
    void applyRemap(EffectGameObject* object,const std::vector<int>& keys,std::unordered_map<int,int>& undo) {
        if(enabled.load(std::memory_order_relaxed) && object && seraphium::triggerRemapEligible(object->m_objectID)) {
            std::vector<int> compact;
            bool use=false;
            try {use=seraphium::compactRemapKeys(keys,m_spawnRemapTriggers,compact);}
            catch(...) {enabled=false;}
            if(use) {GJBaseGameLayer::applyRemap(object,compact,undo);return;}
        }
        GJBaseGameLayer::applyRemap(object,keys,undo);
    }
};
