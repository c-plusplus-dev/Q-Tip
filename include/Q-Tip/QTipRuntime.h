//
// Created by Ayaan on 2026-11-04.
//

#ifndef QTIP_QTIPRUNTIME_H
#define QTIP_QTIPRUNTIME_H

#include <deque>
#include <optional>
#include <vector>
#include <memory>

#include "Events/Event.h"

QTIP_CODE_BEGIN

class ModLoader;

class Window;

enum class ErrorMode {
    DialogAndExit,
    Exit,
    Dialog,
    Continue,
    Ignore
};

enum class ErrorLevel {
    Warning,
    Error,
    Fatal
};

class QTipRuntime {
public:

    static void fetchEvents();

    static std::vector<Window*> windows();

    static std::optional<Event> pollEvent();
    static const Event* peekEvent();

    static void setErrorMode(ErrorMode mode);
    static ErrorMode getErrorMode();

    static void reportError(const char* title, const char* message, ErrorLevel level);

    static void gamepadReceivesEventsInBackground(bool receives);

    static void setTargetFPS(float fps);
    static float deltaTime();
    static float fps();

private:
    using SteadyClock = std::chrono::steady_clock;
    using TimePoint = SteadyClock::time_point;
    using Duration = SteadyClock::duration;

    QTipRuntime();

    ~QTipRuntime();

    std::deque<Event> _events;

    std::vector<Window*> _windows;

    ErrorMode _mode = ErrorMode::DialogAndExit;

    bool _hasInit = false;

    TimePoint _frameBegin;

    Duration _fpsDuration{};

    bool _firstFrame = true;
    float _deltaTime = 0.0f;
    float _fps = 0.0f;

    static void registerWindow(Window* window);
    static void unregisterWindow(Window* window);

    static void replaceWindow(Window* oldWindow, Window* newWindow);

    static void waitForFPS();

    static std::optional<Event> pollEvent(const Window* window);
    static const Event* peekEvent(const Window* window);

    static bool init();

    static QTipRuntime _instance;
    std::unique_ptr<ModLoader> _modInstance;

    friend class Window;
    friend class Renderer;
    friend class Font;
    friend class ModLoader;
};

QTIP_CODE_END

#endif //QTIP_QTIPRUNTIME_H
