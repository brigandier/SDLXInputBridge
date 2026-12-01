#pragma once

#include <SDL3/SDL_gamepad.h>

struct LedPreset {
    Uint8 red;
    Uint8 green;
    Uint8 blue;
    bool all_dualsense_slots;
};

extern const struct LedPreset sonic_cyan_led;

void LoadSharedLedPreset(void);
void ApplySharedLedPreset(SDL_Gamepad *pad, unsigned int index);
void ApplyLedPreset(SDL_Gamepad *pad, unsigned int index, const struct LedPreset *preset);
