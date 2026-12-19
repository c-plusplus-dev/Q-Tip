//
// Created by Ayaan on 2026-09-10.
//

#include "Q-Tip/Mods/ModLoader/ModLoader.h"

#include "Q-Tip/Events/Event.h"
#include "Q-Tip/Mods/Mod.h"

QTIP_CODE_BEGIN

ModLoader ModLoader::instance;

ModLoader::~ModLoader() {
    shutdown();
}

void ModLoader::handleEvent(const Event& event) {
    for (const auto& mod : instance._mods) {
        mod->handleEvent(event);
    }
}

void ModLoader::beforePresent(Window& window) {
    for (const auto& mod : instance._mods) {
        mod->beforePresent(window);
    }
}

void ModLoader::windowCreated(Window& window) {
    for (const auto& mod : instance._mods) {
        mod->windowCreated(window);
    }
}

void ModLoader::windowDestroyed(Window& window) {
    for (const auto& mod : instance._mods) {
        mod->windowDestroyed(window);
    }
}

void ModLoader::shutdown() {
    instance._mods.clear(); // destructor of each mod should call shutdown
}

QTIP_CODE_END
