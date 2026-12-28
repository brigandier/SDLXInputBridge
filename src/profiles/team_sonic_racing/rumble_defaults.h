#pragma once
#include <SDL3/SDL.h>

int TsrProfileActive(void);

static unsigned int TsrRumbleDefault(SDL_Gamepad *pad)
{
    if (!TsrProfileActive())
        return 100;
    if (SDL_GetRealGamepadType(pad) == SDL_GAMEPAD_TYPE_PS5)
        return 125;

    // Some virtual backends keep the hardware IDs but omit the family.
    if (SDL_GetGamepadVendor(pad) == 0x054c) {
        const Uint16 product = SDL_GetGamepadProduct(pad);
        if (product == 0x0ce6 || product == 0x0df2)
            return 125;
    }
    return 100;
}
