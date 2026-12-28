#pragma once

#include "core/feedback/arcade_triggers.h"

enum { TURBO_KICK_MS = 60, TURBO_KICK_STOP_RETRY_MS = 20 };

struct TurboKickState {
    uint64_t event;
    uint32_t last_attempt;
    bool owned;
    bool release_pending;
};

static inline struct ArcadeTriggerFrame BuildTurboKick(enum ArcadeTriggerDevice device,
    unsigned int level, unsigned int duration)
{
    struct ArcadeTriggerFrame frame = {ARCADE_NO_TRIGGERS};
    frame.device = device;
    frame.active = level >= 1 && level <= 3 && duration > 0;
    if (device == ARCADE_IMPULSE) {
        const uint16_t forces[] = {6554, 9830, 13107};
        if (frame.active) {
            frame.motors[0] = frame.motors[1] = forces[level - 1];
            frame.duration_ms = duration;
        }
        return frame;
    }
    // Validity bits and the profile's merged-output tag affect only the triggers.
    frame.effect[0] = 0x0c;
    frame.effect[10] = frame.effect[21] = 0x05;
    frame.effect[39] = 0x53;
    frame.effect[40] = 0x42;
    if (frame.active) {
        uint32_t strengths = 0;
        for (unsigned int zone = 0; zone < 10; ++zone)
            strengths |= (level - 1u) << (zone * 3u);
        for (unsigned int trigger = 10; trigger <= 21; trigger += 11) {
            uint8_t *effect = frame.effect + trigger;
            effect[0] = 0x26;
            effect[1] = 0xff;
            effect[2] = 0x03;
            for (unsigned int byte = 0; byte < 4; ++byte)
                effect[3 + byte] = (uint8_t)(strengths >> (8 * byte));
            effect[9] = 36;
        }
        // Use the light attenuation setting from the adaptive trigger configuration.
        frame.effect[36] = 0x70;
    }
    return frame;
}

static inline bool TickTurboKick(struct TurboKickState *state, enum ArcadeTriggerDevice device,
    uint64_t event, uint32_t now, bool allow_start, ArcadeTriggerSend send, void *context)
{
    const unsigned int level = (uint32_t)event;
    const uint32_t age = now - (uint32_t)(event >> 32);
    const bool fresh = level >= 1 && level <= 3 && age < TURBO_KICK_MS;
    if (fresh && allow_start && state->event != event && !state->release_pending) {
        const struct ArcadeTriggerFrame frame = BuildTurboKick(device, level, TURBO_KICK_MS - age);
        state->event = event;
        state->last_attempt = now;
        state->owned = true;
        state->release_pending = !send(context, &frame);
        return true;
    }
    if (!state->owned)
        return false;
    if (fresh && state->event == event && !state->release_pending)
        return true;
    if (state->release_pending && now - state->last_attempt < TURBO_KICK_STOP_RETRY_MS)
        return true;

    const struct ArcadeTriggerFrame neutral = BuildTurboKick(device, 0, 0);
    state->last_attempt = now;
    state->release_pending = !send(context, &neutral);
    state->owned = state->release_pending;
    return state->owned;
}
