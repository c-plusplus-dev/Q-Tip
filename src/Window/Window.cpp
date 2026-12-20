//
// Created by Ayaan on 2026-08-23.
//

#include "Q-Tip/Window/Window.h"

#include <cmath>
#include <utility>

#include "../include/Helpers.h"

#include <SDL3/SDL.h>

#include "Q-Tip/Mods/ModLoader/ModLoader.h"
#include "Q-Tip/QTipRuntime.h"

QTIP_CODE_BEGIN

Window::Window(const char* title, float width, float height) {
    if (!QTipRuntime::init())
        return;
    if (!open(title, width, height))
        return;

    ModLoader::windowCreated(*this);
    _modLifecycleActive = true;
}

Window::~Window() {
    if (_modLifecycleActive) {
        ModLoader::windowDestroyed(*this);
        _modLifecycleActive = false;
    }

    QTipRuntime::unregisterWindow(this);
    destroy();
}

Window::Window(Window&& other) noexcept
    : _window(other._window),
      _renderer(std::move(other._renderer)),
      _input(std::move(other._input)),
      _width(other._width),
      _height(other._height),
      _shouldClose(other._shouldClose),
      _id(other._id),
      _frameBegin(other._frameBegin),
      _fpsDuration(other._fpsDuration),
      _modLifecycleActive(other._modLifecycleActive) {
    if (_renderer)
        _renderer->_window = this;

    QTipRuntime::replaceWindow(&other, this);

    other._window = nullptr;
    other._renderer.reset();
    other._width = 0;
    other._height = 0;
    other._shouldClose = true;
    other._id = 0;
    other._frameBegin = {};
    other._fpsDuration = Duration::zero();
    other._modLifecycleActive = false;
}

Window& Window::operator=(Window&& other) noexcept {
    if (this == &other) {
        return *this;
    }

    if (_modLifecycleActive) {
        ModLoader::windowDestroyed(*this);
        _modLifecycleActive = false;
    }

    QTipRuntime::unregisterWindow(this);
    destroy();

    _window = other._window;
    _renderer = std::move(other._renderer);
    _input = std::move(other._input);
    _width = other._width;
    _height = other._height;
    _shouldClose = other._shouldClose;
    _id = other._id;
    _frameBegin = other._frameBegin;
    _fpsDuration = other._fpsDuration;
    _modLifecycleActive = other._modLifecycleActive;

    if (_renderer)
        _renderer->_window = this;

    QTipRuntime::replaceWindow(&other, this);

    other._window = nullptr;
    other._renderer.reset();
    other._width = 0;
    other._height = 0;
    other._shouldClose = true;
    other._id = 0;
    other._frameBegin = {};
    other._fpsDuration = Duration::zero();
    other._modLifecycleActive = false;

    return *this;
}

void Window::destroy() {
    QTipRuntime::unregisterWindow(this);

    if (_renderer) {
        _renderer->destroy();
        _renderer.reset();
    }

    if (_window) {
        SDL_StopTextInput(_window);
        SDL_DestroyWindow(_window);
        _window = nullptr;
    }

    _id = 0;
    _width = 0;
    _height = 0;
    _shouldClose = true;
    _frameBegin = {};
}

bool Window::open(const char* title, float width, float height) {
    if (_window)
        return false;

    if (!QTipRuntime::init())
        return false;

    _window = SDL_CreateWindow(
        title,
        static_cast<int>(width),
        static_cast<int>(height),
        SDL_WINDOW_RESIZABLE
    );

    if (!_window) {
        QTipRuntime::reportError(
            "Whoa oh!",
            "The application has encountered an error that may leave the application in an unusable state. "
            "Please contact the creator of the application.",
            ErrorLevel::Fatal
        );
        return false;
    }

    _width = width;
    _height = height;
    _shouldClose = false;

    _renderer.emplace(_window);

    if (!_renderer->_renderer) {
        destroy();
        return false;
    }

    _renderer->_window = this;
    SDL_StartTextInput(_window);

    _id = SDL_GetWindowID(_window);

    QTipRuntime::registerWindow(this);

    return true;
}

void Window::close() {
    destroy();
}

void Window::requestClose() {
    _shouldClose = true;
}

bool Window::isOpen() const {
    return _window != nullptr;
}

Renderer* Window::operator->() {
    return &_renderer.value();
}

void Window::show() {
    SDL_ShowWindow(_window);
}

void Window::hide() {
    SDL_HideWindow(_window);
}

void Window::setTitle(const char* title) {
    SDL_SetWindowTitle(_window, title);
}

void Window::setSize(float width, float height) {
    SDL_SetWindowSize(
        _window,
        static_cast<int>(width),
        static_cast<int>(height)
    );

    _width = width;
    _height = height;
}

void Window::setTargetFPS(float fps) {
    if (fps <= 0.0f || !std::isfinite(fps)) {
        _fpsDuration = Duration::zero();
        return;
    }

    const double secondsPerFrame = 1.0 / static_cast<double>(fps);
    const double maximumSeconds =
        std::chrono::duration<double>(Duration::max()).count();

    if (!std::isfinite(secondsPerFrame) || secondsPerFrame >= maximumSeconds) {
        _fpsDuration = Duration::max();
        return;
    }

    _fpsDuration = std::chrono::duration_cast<Duration>(
        std::chrono::duration<double>(secondsPerFrame)
    );

    // A very high requested FPS can round down to a zero clock duration.
    // Keep the cap enabled at the clock's finest representable interval.
    if (_fpsDuration <= Duration::zero())
        _fpsDuration = Duration{1};
}

[[nodiscard]] float Window::width() const {
    return _width;
}

[[nodiscard]] float Window::height() const {
    return _height;
}

Point Window::size() const {
    return {_width, _height};
}

[[nodiscard]] bool Window::shouldClose() const {
    return _shouldClose;
}

Renderer& Window::getRenderer() {
    return _renderer.value();
}

Input& Window::input() {
    return _input;
}

void Window::handleEvent(const Event& event) {
    _input.processEvent(event);

    switch (event.type) {
    case EventType::ApplicationQuit:
    case EventType::WindowCloseRequested:
        _shouldClose = true;
        break;

    case EventType::WindowResized:
        _width = static_cast<float>(event.window.width);
        _height = static_cast<float>(event.window.height);
        break;

    default:
        break;
    }
}

std::optional<Event> Window::pollEvent() const {
    return QTipRuntime::pollEvent(this);
}

const Event* Window::peekEvent() const {
    return QTipRuntime::peekEvent(this);
}

void Window::beginFrame() {
    _input.beginFrame();
    _frameBegin = SteadyClock::now();
}

Window::operator SDL_Window*() const {
    return _window;
}

QTIP_CODE_END