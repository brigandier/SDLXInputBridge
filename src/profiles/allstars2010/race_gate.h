#pragma once

#include <stdbool.h>
#include <stdint.h>

enum {
    ALL_STARS_COUNTDOWN_PHASE = 59,
    ALL_STARS_RACE_PHASE = 60,
    ALL_STARS_FINISHING_PHASE = 61,
    ALL_STARS_RACE_SCREEN = 44,
    ALL_STARS_CLOCK_TIMEOUT_MS = 150
};

struct RaceFrame {
    uint32_t phase, screen, racers, humans, counter;
    bool running;
    uint32_t countdown_limit;
};

struct RaceClock {
    uint32_t previous;
    uint64_t moved_at;
    unsigned int advances;
    bool countdown;
};

static inline bool AllStarsRaceGate(struct RaceClock *clock, struct RaceFrame frame, uint64_t now)
{
    const bool countdown = frame.phase == ALL_STARS_COUNTDOWN_PHASE;
    const bool in_race = frame.running &&
        (frame.phase == ALL_STARS_RACE_PHASE || frame.phase == ALL_STARS_FINISHING_PHASE) && frame.counter;
    const bool in_countdown = countdown && frame.countdown_limit && frame.countdown_limit <= 1000 &&
        frame.counter <= frame.countdown_limit + 1;
    if ((!in_race && !in_countdown) ||
        frame.screen != ALL_STARS_RACE_SCREEN || !frame.humans || frame.humans > 4 ||
        frame.humans > frame.racers || frame.racers > 16) {
        *clock = (struct RaceClock){0};
        return false;
    }
    if (clock->countdown != countdown || (!countdown && frame.counter < clock->previous) || now < clock->moved_at) {
        *clock = (struct RaceClock){0};
        clock->countdown = countdown;
    }
    const bool stale = clock->advances && now - clock->moved_at > ALL_STARS_CLOCK_TIMEOUT_MS;
    if (stale)
        clock->advances = 0;
    // The HUD timer restarts for each digit while the countdown is active.
    if (clock->previous && (countdown ? frame.counter != clock->previous : frame.counter > clock->previous)) {
        clock->moved_at = now;
        if (clock->advances < 2)
            ++clock->advances;
    }
    clock->previous = frame.counter;
    return clock->advances == 2;
}
