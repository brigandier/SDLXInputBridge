#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

enum { STARS_MOTOR_POWER_OFFSET = 36, STARS_TRIGGER_REDUCTION = 7 };

static inline void EncodeStarsResistance(uint8_t *effect, uint16_t amount, bool ramp)
{
    enum { OFF = 0x05, POSITIONAL_FEEDBACK = 0x21, ZONES = 10, FREE_ZONES = 2 };
    memset(effect, 0, 11);
    effect[0] = OFF;
    if (!amount)
        return;

    // The attenuated ramp uses two hardware levels at the 10% test setting.
    const unsigned int scale = ramp ? 16 : 8;
    unsigned int maximum = ((uint32_t)amount * scale + 65534) / 65535;
    if (maximum > 2)
        maximum = 2;
    uint16_t mask = 0;
    uint32_t strengths = 0;
    const unsigned int start = ramp ? 1 : FREE_ZONES;
    const unsigned int initial = ramp ? 1 : 0;
    const unsigned int span = ZONES - 1 - start;
    for (unsigned int zone = start; zone < ZONES; ++zone) {
        const unsigned int level = initial + ((maximum - initial) * (zone - start) + (span + 1) / 2) / span;
        if (level) {
            mask |= (uint16_t)(1u << zone);
            strengths |= (level - 1u) << (3 * zone);
        }
    }
    effect[0] = POSITIONAL_FEEDBACK;
    effect[1] = (uint8_t)mask;
    effect[2] = (uint8_t)(mask >> 8);
    for (unsigned int i = 0; i < 4; ++i)
        effect[3 + i] = (uint8_t)(strengths >> (8 * i));
}
