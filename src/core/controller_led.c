#include "controller_led.h"
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_timer.h>

/* SDL 3.4.16 caches identical RGB requests for five seconds, even on failure. */
enum { LED_REFRESH_MS = 5000 };

struct ControllerLed {
    SDL_Gamepad *pad;
    Uint64 refresh_at;
    Uint8 red, green, blue;
    bool requested;
    bool overridden;
};
static struct ControllerLed lights[4];

static struct ControllerLed *FindControllerLed(SDL_Gamepad *pad)
{
    if (pad) {
        for (unsigned int i = 0; i < SDL_arraysize(lights); ++i) {
            if (lights[i].pad == pad)
                return &lights[i];
        }
    }
    return NULL;
}

static bool SendControllerLed(struct ControllerLed *light)
{
    const bool capable = GamepadHasRgbLed(light->pad);
    const bool sent = capable && SDL_SetGamepadLED(light->pad, light->red, light->green, light->blue);
    const Uint64 now = SDL_GetTicks();
    light->refresh_at = now + LED_REFRESH_MS;
    return sent;
}

void RegisterBridgeControllerLed(SDL_Gamepad *pad, unsigned int index)
{
    if (index < SDL_arraysize(lights))
        lights[index] = (struct ControllerLed){.pad = pad};
}

void ForgetBridgeControllerLed(unsigned int index)
{
    if (index < SDL_arraysize(lights))
        lights[index] = (struct ControllerLed){0};
}

static bool RequestControllerLed(SDL_Gamepad *pad, Uint8 red, Uint8 green, Uint8 blue, bool override)
{
    struct ControllerLed *light = FindControllerLed(pad);
    if (!light)
        return SDL_SetGamepadLED(pad, red, green, blue);
    if (light->overridden && !override)
        return true;
    light->red = red;
    light->green = green;
    light->blue = blue;
    light->requested = true;
    light->overridden = override;
    return SendControllerLed(light);
}

bool SetBridgeControllerLed(SDL_Gamepad *pad, Uint8 red, Uint8 green, Uint8 blue)
{
    return RequestControllerLed(pad, red, green, blue, false);
}

bool SetBridgeControllerLedOverride(SDL_Gamepad *pad, Uint8 red, Uint8 green, Uint8 blue)
{
    return RequestControllerLed(pad, red, green, blue, true);
}

void RefreshBridgeControllerLed(SDL_Gamepad *pad)
{
    struct ControllerLed *light = FindControllerLed(pad);
    if (light && light->requested && SDL_GetTicks() >= light->refresh_at)
        SendControllerLed(light);
}
