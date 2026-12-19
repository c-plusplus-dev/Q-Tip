#ifndef QTIP_MODLOADER_TPP
#define QTIP_MODLOADER_TPP

#include "Q-Tip/QTipRuntime.h"

QTIP_CODE_BEGIN

template<ModType M>
void ModLoader::load() {
    QTipRuntime::init();

    for (const auto& mod : instance._mods) {
        if (dynamic_cast<M*>(mod.get())) {
            return; // Already loaded
        }
    }

    auto mod = std::make_unique<M>();

    mod->init();

    instance._mods.push_back(std::move(mod));
}

template <ModType M>
M* ModLoader::mod() {
    for (const auto& mod : instance._mods) {
        if (auto* result = dynamic_cast<M*>(mod.get())) {
            return result;
        }
    }

    throw std::logic_error("Requested Mod \"" + std::string(M::NAME) + "\" is not loaded");
}

QTIP_CODE_END

#endif
