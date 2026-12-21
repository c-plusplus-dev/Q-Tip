#include <Q-Tip/Clock.h>

QTIP_CODE_BEGIN

Clock::Clock() {
    start = SteadyClock::now();
    lastCall = start;
    lastDelta = start;
}

ms Clock::now() const {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        SteadyClock::now() - start
    ).count();
}

ms Clock::elapsedFromLastCall() {
    const auto current = SteadyClock::now();

    const auto delta = std::chrono::duration_cast<std::chrono::milliseconds>(
        current - lastCall
    ).count();

    lastCall = current;
    return delta;
}

float Clock::deltaTime() {
    const auto current = SteadyClock::now();

    const float delta = std::chrono::duration<float>(
        current - lastDelta
    ).count();

    lastDelta = current;
    return delta;
}

QTIP_CODE_END
