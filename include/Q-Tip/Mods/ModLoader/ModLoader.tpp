#ifndef QTIP_MODLOADER_TPP
#define QTIP_MODLOADER_TPP

#include "Q-Tip/QTipRuntime.h"

QTIP_CODE_BEGIN

template<ModType M>
void ModLoader::load() {
    if (!_modInstance)
        return;
    
    if (!QTipRuntime::init())
        return;

    for (const auto& mod : _modInstance->_mods) {
        if (dynamic_cast<M*>(mod.get())) {
            return; // Already loaded
        }
    }

    auto mod = std::make_unique<M>();

    mod->init();

    _modInstance->_mods.push_back(std::move(mod));
}

template <ModType M>
M* ModLoader::mod() {
    if (!_modInstance)
        return nullptr;
    
    for (const auto& mod : _modInstance->_mods) {
        if (auto* result = dynamic_cast<M*>(mod.get())) {
            return result;
        }
    }

    return nullptr;
}

QTIP_CODE_END

#endif
