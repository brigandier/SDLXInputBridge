#pragma once

#include <stdbool.h>
#include <stdint.h>

enum ArcadeTriggerDevice { ARCADE_NO_TRIGGERS, ARCADE_IMPULSE, ARCADE_DUALSENSE };
enum ArcadeTriggerAxis { ARCADE_AXIS_OFF = -1, ARCADE_AXIS_LEFT, ARCADE_AXIS_RIGHT };

struct ArcadeTriggerConfig {
    bool enabled;
    unsigned int left_percent, right_percent;
    unsigned int left_hz, right_hz;
    uint16_t deadzone;
};

struct ArcadeTriggerSample {
    bool racing, focused, enabled;
    uint64_t observed_at;
    uint16_t axes[2]; // Physical LT/RT pressure normalized to 0..65535.
    enum ArcadeTriggerAxis bindings[2];
};

struct ArcadeTriggerFrame {
    enum ArcadeTriggerDevice device;
    uint16_t motors[2];
    unsigned int duration_ms;
    uint8_t effect[47];
    bool active;
};

typedef bool (*ArcadeTriggerSend)(void *context, const struct ArcadeTriggerFrame *frame);

struct ArcadeTriggers {
    enum ArcadeTriggerDevice device;
    uint64_t generation, last_attempt, last_clock;
    bool connected, owned, faulted, attempted, clock_started, stopping;
    struct ArcadeTriggerFrame last;
};

struct ArcadeTriggerConfig ArcadeTriggerDefaults(void);
bool BuildArcadeTriggerFrame(enum ArcadeTriggerDevice device,
    const struct ArcadeTriggerConfig *config, const struct ArcadeTriggerSample *sample,
    uint64_t now, struct ArcadeTriggerFrame *frame);

// Each instance and callback belongs to one physical device. Serialize all calls.
// Connect claims exclusive trigger ownership; tick immediately to clear stale
// device output. Do not connect for unknown games or competing native effects.
uint64_t ConnectArcadeTriggers(struct ArcadeTriggers *state, enum ArcadeTriggerDevice device);
bool TickArcadeTriggers(struct ArcadeTriggers *state, uint64_t generation,
    const struct ArcadeTriggerConfig *config, const struct ArcadeTriggerSample *sample,
    uint64_t now, ArcadeTriggerSend send, void *context);
// Call before closing a connected device. A failed stop keeps ownership for retry.
bool StopArcadeTriggers(struct ArcadeTriggers *state, uint64_t generation,
    ArcadeTriggerSend send, void *context);
// Only after a physical disconnect/close. Never reuse an old connection token.
void ForgetArcadeTriggers(struct ArcadeTriggers *state);
