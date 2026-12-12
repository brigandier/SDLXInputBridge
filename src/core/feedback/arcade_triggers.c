#include "arcade_triggers.h"

#include <limits.h>
#include <string.h>

enum { CONTEXT_MAX_AGE_MS = 100, UPDATE_MS = 50, STOP_RETRY_MS = 20,
       IMPULSE_DURATION_MS = 150, MAX_PERCENT = 25, FIRST_ZONE = 2 };

struct ArcadeTriggerConfig ArcadeTriggerDefaults(void)
{
    return (struct ArcadeTriggerConfig){true, 20, 15, 28, 20, 2056};
}

static bool ValidDevice(enum ArcadeTriggerDevice device)
{
    return device == ARCADE_IMPULSE || device == ARCADE_DUALSENSE;
}

static void Neutral(enum ArcadeTriggerDevice device, struct ArcadeTriggerFrame *frame)
{
    memset(frame, 0, sizeof(*frame));
    frame->device = device;
    if (device == ARCADE_DUALSENSE) {
        // Only adaptive-trigger validity bits. Do not own rumble, RGB or audio.
        frame->effect[0] = 0x0c;
        frame->effect[10] = frame->effect[21] = 0x05;
    }
}

static bool ValidConfig(const struct ArcadeTriggerConfig *config)
{
    return config && config->left_percent <= MAX_PERCENT &&
        config->right_percent <= MAX_PERCENT && config->left_hz >= 1 &&
        config->left_hz <= 40 && config->right_hz >= 1 &&
        config->right_hz <= 40 && config->deadzone < UINT16_MAX;
}

static void EncodeVibration(uint8_t *effect, uint16_t amount, unsigned int hz)
{
    if (!amount)
        return;
    // The device has eight amplitude levels. Quantize only at this boundary.
    unsigned int level = ((uint32_t)amount * 8u + 65534u) / 65535u;
    // Rounding 25% of 65535 produces 16384; never let that select level three.
    if (level > 2)
        level = 2;
    uint32_t amplitudes = 0;
    uint16_t mask = 0;
    for (unsigned int zone = FIRST_ZONE; zone < 10; ++zone) {
        mask |= (uint16_t)(1u << zone);
        amplitudes |= (level - 1u) << (zone * 3u);
    }
    memset(effect, 0, 11);
    effect[0] = 0x26;
    effect[1] = (uint8_t)mask;
    effect[2] = (uint8_t)(mask >> 8);
    for (unsigned int byte = 0; byte < 4; ++byte)
        effect[3 + byte] = (uint8_t)(amplitudes >> (byte * 8));
    effect[9] = (uint8_t)hz;
}

bool BuildArcadeTriggerFrame(enum ArcadeTriggerDevice device,
    const struct ArcadeTriggerConfig *config, const struct ArcadeTriggerSample *sample,
    uint64_t now, struct ArcadeTriggerFrame *frame)
{
    if (!frame)
        return false;
    Neutral(device, frame);
    if (!ValidDevice(device) || !ValidConfig(config))
        return false;
    if (!config->enabled || !sample || !sample->racing || !sample->focused || !sample->enabled ||
        sample->observed_at > now || now - sample->observed_at > CONTEXT_MAX_AGE_MS)
        return true;

    unsigned int frequency[2] = {0};
    const unsigned int percent[2] = {config->left_percent, config->right_percent};
    const unsigned int hz[2] = {config->left_hz, config->right_hz};
    for (unsigned int logical = 0; logical < 2; ++logical) {
        const enum ArcadeTriggerAxis axis = sample->bindings[logical];
        if (axis == ARCADE_AXIS_OFF)
            continue;
        if (axis != ARCADE_AXIS_LEFT && axis != ARCADE_AXIS_RIGHT) {
            Neutral(device, frame);
            return false;
        }
        const uint16_t pressure = sample->axes[axis];
        if (pressure <= config->deadzone)
            continue;
        const uint32_t normalized = (uint32_t)(pressure - config->deadzone) * 65535u /
            (65535u - config->deadzone);
        const uint16_t amount = (uint16_t)((normalized * percent[logical] + 50u) / 100u);
        // Multiple logical outputs bound to one physical axis are merged once.
        if (amount > frame->motors[axis]) {
            frame->motors[axis] = amount;
            frequency[axis] = hz[logical];
        }
    }
    frame->active = frame->motors[0] || frame->motors[1];
    if (device == ARCADE_IMPULSE) {
        frame->duration_ms = frame->active ? IMPULSE_DURATION_MS : 0;
    } else {
        EncodeVibration(frame->effect + 21, frame->motors[0], frequency[0]);
        EncodeVibration(frame->effect + 10, frame->motors[1], frequency[1]);
    }
    return true;
}

uint64_t ConnectArcadeTriggers(struct ArcadeTriggers *state, enum ArcadeTriggerDevice device)
{
    if (!state || state->connected || state->owned || !ValidDevice(device) ||
        state->generation == UINT64_MAX)
        return 0;
    const uint64_t generation = state->generation + 1;
    *state = (struct ArcadeTriggers){0};
    state->generation = generation;
    state->device = device;
    state->connected = true;
    // The caller explicitly grants exclusive trigger ownership. Clear any
    // previous device effect on the first tick, even when context is unknown.
    state->owned = true;
    return generation;
}

static bool SendFrame(struct ArcadeTriggers *state, const struct ArcadeTriggerFrame *frame,
    uint64_t now, ArcadeTriggerSend send, void *context)
{
    state->last_attempt = now;
    state->attempted = true;
    state->stopping = !frame->active;
    // A rejected write is ambiguous: retain ownership until a stop succeeds.
    if (frame->active)
        state->owned = true;
    if (!send(context, frame)) {
        state->faulted = true;
        return false;
    }
    state->owned = frame->active;
    state->last = *frame;
    return true;
}

bool TickArcadeTriggers(struct ArcadeTriggers *state, uint64_t generation,
    const struct ArcadeTriggerConfig *config, const struct ArcadeTriggerSample *sample,
    uint64_t now, ArcadeTriggerSend send, void *context)
{
    if (!state || !state->connected || !generation || generation != state->generation || !send)
        return false;
    if (state->clock_started && now < state->last_clock)
        state->faulted = true;
    state->last_clock = now;
    state->clock_started = true;
    struct ArcadeTriggerFrame desired;
    const bool valid = BuildArcadeTriggerFrame(state->device, config, sample, now, &desired);
    if (!valid || state->faulted)
        Neutral(state->device, &desired);
    if (!desired.active) {
        if (!state->owned)
            return valid && !state->faulted;
        // A transition to neutral bypasses the normal update throttle.
        if (state->stopping && state->attempted && now >= state->last_attempt &&
            now - state->last_attempt < STOP_RETRY_MS)
            return false;
        const bool stopped = SendFrame(state, &desired, now, send, context);
        return valid && stopped && !state->faulted;
    }
    const bool reducing = desired.motors[0] < state->last.motors[0] ||
        desired.motors[1] < state->last.motors[1];
    if (!reducing && state->last.active && state->attempted && now >= state->last_attempt &&
        now - state->last_attempt < UPDATE_MS)
        return true;
    return SendFrame(state, &desired, now, send, context);
}

bool StopArcadeTriggers(struct ArcadeTriggers *state, uint64_t generation,
    ArcadeTriggerSend send, void *context)
{
    if (!state || !state->connected || !generation || generation != state->generation || !send)
        return false;
    state->faulted = true;
    if (!state->owned)
        return true;
    struct ArcadeTriggerFrame neutral;
    Neutral(state->device, &neutral);
    return SendFrame(state, &neutral, state->last_clock, send, context);
}

void ForgetArcadeTriggers(struct ArcadeTriggers *state)
{
    if (state) {
        const uint64_t generation = state->generation;
        *state = (struct ArcadeTriggers){0};
        state->generation = generation;
    }
}
