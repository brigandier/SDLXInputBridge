#pragma once

#include <SDL3/SDL_gamepad.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Internal API: slot registration, updates and recovery use the bridge slot lock. */
void RegisterBridgeControllerLed(SDL_Gamepad *pad, unsigned int index);
void ForgetBridgeControllerLed(unsigned int index);
void RefreshBridgeControllerLed(SDL_Gamepad *pad);
bool SetBridgeControllerLed(SDL_Gamepad *pad, Uint8 red, Uint8 green, Uint8 blue);
bool SetBridgeControllerLedOverride(SDL_Gamepad *pad, Uint8 red, Uint8 green, Uint8 blue);

#ifdef __cplusplus
}
#endif

static inline bool GamepadHasRgbLed(SDL_Gamepad *pad)
{
    return SDL_GetBooleanProperty(SDL_GetGamepadProperties(pad),
        SDL_PROP_GAMEPAD_CAP_RGB_LED_BOOLEAN, false);
}
