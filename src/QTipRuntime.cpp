//
// Created by Ayaan on 2026-08-23.
//

#include "Q-Tip/QTipRuntime.h"

#include <SDL3_ttf/SDL_ttf.h>

#include "include/Helpers.h"
#include <Q-Tip/Logger/Log.h>

#include "include/Q-TipHelpers.h"
#include "include/stdHelpers.h"
#include "Q-Tip/Mods/ModLoader/ModLoader.h"
#include "Q-Tip/Window/Window.h"

namespace {
    std::unordered_map<GamepadID, SDL_Gamepad*> gamepads;
}

QTIP_CODE_BEGIN

QTipRuntime QTipRuntime::_instance;

QTipRuntime::QTipRuntime() {
    _modInstance = ModLoader::create();
    setTargetFPS(0); // unlimited default
}

QTipRuntime::~QTipRuntime() {
    if (!_hasInit) return;

    ModLoader::shutdown();

    TTF_Quit();

    for (auto& [id, gamepad] : gamepads)
        SDL_CloseGamepad(gamepad);

    gamepads.clear();

    SDL_Quit();
}

void QTipRuntime::fetchEvents() {
    if (!_instance._hasInit)
        if (!init())
            return;

    waitForFPS();

    const auto now = SteadyClock::now();

    if (_instance._firstFrame) {
        _instance._firstFrame = false;
        _instance._deltaTime = 0.0f;
        _instance._fps = 0.0f;
    } else {
        _instance._deltaTime = std::chrono::duration<float>(
            now - _instance._frameBegin
        ).count();

        if (_instance._deltaTime > 0.0f) {
            const float instantaneousFPS = 1.0f / _instance._deltaTime;

            constexpr float smoothing = 0.1f;

            if (_instance._fps == 0.0f)
                _instance._fps = instantaneousFPS;
            else
                _instance._fps += smoothing * (instantaneousFPS - _instance._fps);
        }
    }

    _instance._frameBegin = now;

    for (Window* window : _instance._windows)
        window->beginFrame();

    SDL_Event e;
    _instance._events.clear();
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_EVENT_GAMEPAD_ADDED) {
            const auto id = e.gdevice.which;

            if (!gamepads.contains(id)) {
                SDL_Gamepad* gamepad = SDL_OpenGamepad(id);

                if (!gamepad) {
                    QTipLog(
                        fmt("Failed to open gamepad: %s", SDL_GetError()),
                        LOG_WARNING
                    );
                } else {
                    gamepads.emplace(id, gamepad);
                }
            }
        }

        else if (e.type == SDL_EVENT_GAMEPAD_REMOVED) {
            const auto id = e.gdevice.which;

            if (auto it = gamepads.find(id); it != gamepads.end()) {
                SDL_CloseGamepad(it->second);
                gamepads.erase(it);
            }
        }

        if (auto event = translateEvent(e)) {
            _instance._events.push_back(event.value());
        } else
            continue;
        auto& event = _instance._events.back();

        ModLoader::handleEvent(event);

        if (e.type == SDL_EVENT_QUIT) {
            for (Window* window : _instance._windows)
                window->handleEvent(event);

            continue;
        }

        std::uint32_t windowID = event.windowID;

        for (Window* window : _instance._windows) {
            if (window->_id == windowID) {
                window->handleEvent(event);
                break;
            }
        }
    }
}

std::vector<Window*> QTipRuntime::windows() {
    return _instance._windows;
}

std::optional<Event> QTipRuntime::pollEvent() {
    if (_instance._events.empty())
        return std::nullopt;
    return Detail::extract_front(_instance._events);
}

const Event* QTipRuntime::peekEvent() {
    if (_instance._events.empty())
        return nullptr;
    return &_instance._events.front();
}

void QTipRuntime::setErrorMode(ErrorMode mode) {
    _instance._mode = mode;
}

ErrorMode QTipRuntime::getErrorMode() {
    return _instance._mode;
}

void QTipRuntime::reportError(
    const char* title,
    const char* message,
    ErrorLevel level
) {
    if (level == ErrorLevel::Warning) {
        QTipLog(message, LOG_WARNING);
        return;
    }

    if (level == ErrorLevel::Error) {
        QTipLog(message, LOG_ERROR);
        return;
    }

    // Fatal error
    switch (_instance._mode) {
    case ErrorMode::DialogAndExit:
        if (!SDL_ShowSimpleMessageBox(
            SDL_MESSAGEBOX_ERROR,
            title,
            message,
            nullptr
        )) {
            QTipLog(
                "Could not display fatal error dialog.",
                LOG_ERROR
            );
            QTipLog(message, LOG_FATAL);
        }

        std::exit(EXIT_FAILURE);

    case ErrorMode::Exit:
        QTipLog(message, LOG_FATAL);
        std::exit(EXIT_FAILURE);

    case ErrorMode::Dialog:
        if (!SDL_ShowSimpleMessageBox(
            SDL_MESSAGEBOX_ERROR,
            title,
            message,
            nullptr
        )) {
            QTipLog(message, LOG_FATAL);
        }
        return;

    case ErrorMode::Continue:
        QTipLog(message, LOG_FATAL);
        return;

    case ErrorMode::Ignore:
        return;
    }
}

void QTipRuntime::gamepadReceivesEventsInBackground(bool receives) {
    if (!_instance._hasInit)
        if (!init())
            return;
    SDL_SetHint(
        SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,
        receives ? "1" : "0"
    );
}

void QTipRuntime::setTargetFPS(float fps) {
    if (fps <= 0.0f || !std::isfinite(fps)) {
        _instance._fpsDuration = Duration::zero();
        return;
    }

    const double secondsPerFrame = 1.0 / static_cast<double>(fps);
    const double maximumSeconds =
        std::chrono::duration<double>(Duration::max()).count();

    if (!std::isfinite(secondsPerFrame) || secondsPerFrame >= maximumSeconds) {
        _instance._fpsDuration = Duration::max();
        return;
    }

    _instance._fpsDuration = std::chrono::duration_cast<Duration>(
        std::chrono::duration<double>(secondsPerFrame)
    );

    // A very high requested FPS can round down to a zero clock duration.
    // Keep the cap enabled at the clock's finest representable interval.
    if (_instance._fpsDuration <= Duration::zero())
        _instance._fpsDuration = Duration{1};
}

float QTipRuntime::deltaTime() {
    return _instance._deltaTime;
}

float QTipRuntime::fps() {
    return _instance._fps;
}

void QTipRuntime::registerWindow(Window* window) {
    if (!window)
        return;

    if (std::ranges::find(_instance._windows, window) == _instance._windows.end())
        _instance._windows.push_back(window);
}

void QTipRuntime::unregisterWindow(Window* window) {
    std::erase(_instance._windows, window);
}

void QTipRuntime::replaceWindow(Window* oldWindow, Window* newWindow) {
    if (!oldWindow || !newWindow || oldWindow == newWindow)
        return;

    const auto it = std::ranges::find(_instance._windows, oldWindow);

    // Moving an unregistered/closed Window must not register it as a side effect.
    if (it == _instance._windows.end())
        return;

    *it = newWindow;
}

void QTipRuntime::waitForFPS() {
    if (_instance._fpsDuration <= Duration::zero() ||
        _instance._frameBegin == TimePoint{}) {
        return;
    }

    const auto elapsed = SteadyClock::now() - _instance._frameBegin;

    if (elapsed >= _instance._fpsDuration)
        return;

    const auto remaining = _instance._fpsDuration - elapsed;
    const auto remainingNanoseconds =
        std::chrono::duration_cast<std::chrono::nanoseconds>(remaining);

    if (remainingNanoseconds > std::chrono::nanoseconds::zero()) {
        SDL_DelayNS(static_cast<Uint64>(remainingNanoseconds.count()));
    }
}

std::optional<Event> QTipRuntime::pollEvent(const Window* window) {
    for (auto it = _instance._events.begin(); it != _instance._events.end(); ++it) {
        if (it->windowID == window->_id)
            return Detail::extract(_instance._events, it);
    }

    return std::nullopt;
}

const Event* QTipRuntime::peekEvent(const Window* window) {
    for (auto& _event : _instance._events) {
        if (_event.windowID == window->_id)
            return &_event;
    }

    return nullptr;
}

bool QTipRuntime::init() {
    if (_instance._hasInit) return true;
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        reportError(
            "Oopsie!",
            "The application has failed to initialize. "
            "Please contact the creator of the application.",
            ErrorLevel::Fatal
        );
        std::cout << fmt("SDL_Init failed: %s", SDL_GetError()).c_str() << std::endl;
        return false;
    }

    if (!TTF_Init()) {
        const std::string error = SDL_GetError();

        SDL_Quit(); // quit sdl3

        reportError(
            "Whoopsie!",
            "The application has failed to initialize. "
            "Please contact the creator of the application.",
            ErrorLevel::Fatal
        );
        std::cout << fmt("TTF_Init failed: %s", error.c_str()) << std::endl;
        return false;
    }

    SDL_SetGamepadEventsEnabled(true);

    _instance._hasInit = true;
    return true;
}

QTIP_CODE_END
