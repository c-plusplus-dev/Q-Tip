#ifndef QTIP_CLOCK_H
#define QTIP_CLOCK_H
#include <Q-Tip/Config.h>
#include <chrono>
#include <cstdint>

QTIP_CODE_BEGIN

typedef uint64_t ms;

class Clock {
public:
    Clock();

    [[nodiscard]] ms now() const;

    [[nodiscard]] ms elapsedFromLastCall();

    [[nodiscard]] float deltaTime();

private:
    using SteadyClock = std::chrono::steady_clock;
    using TimePoint = SteadyClock::time_point;

    TimePoint start;
    TimePoint lastCall;
    TimePoint lastDelta;
};

QTIP_CODE_END

#endif // QTIP_CLOCK_H
