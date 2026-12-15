#pragma once

#include <SDL3/SDL_gamepad.h>

struct LedPreset {
    Uint8 colors[4][3];
    bool per_player;
    bool all_dualsense_slots;
    unsigned int player_count; // Zero applies the existing four-slot limit.
};

extern const struct LedPreset sonic_cyan_led;
extern const struct LedPreset racing_player_leds;

void LoadSharedLedPreset(void);
void ApplySharedLedPreset(SDL_Gamepad *pad, unsigned int index);
void ApplyLedPreset(SDL_Gamepad *pad, unsigned int index, const struct LedPreset *preset);
