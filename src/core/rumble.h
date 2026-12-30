#pragma once

#include <windows.h>
#include <Xinput.h>
#include <SDL3/SDL_gamepad.h>

struct RumbleState {
    XINPUT_VIBRATION requested;
    ULONGLONG refresh_at;
    unsigned int retries;
};

bool CanRumbleGamepad(SDL_Gamepad *pad);
void ApplyGamepadRumble(SDL_Gamepad *pad, unsigned int index, struct RumbleState *state,
    bool active, ULONGLONG now);
void SetGamepadRumble(SDL_Gamepad *pad, unsigned int index, struct RumbleState *state,
    const XINPUT_VIBRATION *requested, bool active);

static inline void BoostControllerRumble(WORD *low, WORD *high, DWORD scale)
{
    // Apply the same gain to both motors and taper it to zero at full strength.
    const DWORD peak = *low > *high ? *low : *high;
    const DWORD headroom = 65535u - peak;
    *low += (WORD)((*low * headroom + scale / 2) / scale);
    *high += (WORD)((*high * headroom + scale / 2) / scale);
}
