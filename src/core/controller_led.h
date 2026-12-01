#pragma once

#include <SDL3/SDL_gamepad.h>

static inline bool GamepadHasRgbLed(SDL_Gamepad *pad)
{
    return SDL_GetBooleanProperty(SDL_GetGamepadProperties(pad),
        SDL_PROP_GAMEPAD_CAP_RGB_LED_BOOLEAN, false);
}
