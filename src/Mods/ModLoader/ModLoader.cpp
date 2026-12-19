//
// Created by Ayaan on 2026-09-10.
//

#include "Q-Tip/Mods/ModLoader/ModLoader.h"

#include "Q-Tip/Events/Event.h"
#include "Q-Tip/Mods/Mod.h"

QTIP_CODE_BEGIN

ModLoader* ModLoader::_modInstance = nullptr;

ModLoader::ModLoader() {
    _modInstance = this;
}

ModLoader::~ModLoader() {
    shutdown();
    _modInstance = nullptr;
}

void ModLoader::handleEvent(const Event& event) {
    if (!_modInstance)
        return;
    for (const auto& mod : _modInstance->_mods) {
        mod->handleEvent(event);
    }
}

void ModLoader::beforePresent(Window& window) {
    if (!_modInstance)
        return;
    for (const auto& mod : _modInstance->_mods) {
        mod->beforePresent(window);
    }
}

void ModLoader::windowCreated(Window& window) {
    if (!_modInstance)
        return;
    for (const auto& mod : _modInstance->_mods) {
        mod->windowCreated(window);
    }
}

void ModLoader::windowDestroyed(Window& window) {
    if (!_modInstance)
        return;
    for (const auto& mod : _modInstance->_mods) {
        mod->windowDestroyed(window);
    }
}

void ModLoader::shutdown() {
    if (!_modInstance)
        return;
    for (const auto& mod : _modInstance->_mods) {
        mod->shutdown();
    }

    _modInstance->_mods.clear();
}

QTIP_CODE_END
