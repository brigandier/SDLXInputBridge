#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#include "led_presets.h"
#include "core/controller_led.h"

const struct LedPreset sonic_cyan_led = {0, 204, 238, true};

// Games whose only integration is a fixed RGB color belong here.
static const struct {
    const wchar_t *executable;
    const struct LedPreset *preset;
} shared_led_presets[] = {
    {L"Sonic & SEGA All-Stars Racing.exe", &sonic_cyan_led},
    {L"Sonic_vis.exe", &sonic_cyan_led},
    {L"Sonic_xp.exe", &sonic_cyan_led},
    {L"Sonic.exe", &sonic_cyan_led}
};

static const struct LedPreset *active_preset;

void LoadSharedLedPreset(void)
{
    active_preset = NULL;
    wchar_t path[1024];
    const DWORD length = GetModuleFileNameW(NULL, path, ARRAYSIZE(path));
    if (!length || length >= ARRAYSIZE(path))
        return;
    const wchar_t *name = wcsrchr(path, L'\\');
    name = name ? name + 1 : path;
    for (size_t i = 0; i < ARRAYSIZE(shared_led_presets); ++i) {
        if (lstrcmpiW(name, shared_led_presets[i].executable) == 0) {
            active_preset = shared_led_presets[i].preset;
            return;
        }
    }
}

void ApplyLedPreset(SDL_Gamepad *pad, unsigned int index, const struct LedPreset *preset)
{
    if ((index == 0 || (preset->all_dualsense_slots &&
            SDL_GetRealGamepadType(pad) == SDL_GAMEPAD_TYPE_PS5)) && GamepadHasRgbLed(pad))
        SDL_SetGamepadLED(pad, preset->red, preset->green, preset->blue);
}

void ApplySharedLedPreset(SDL_Gamepad *pad, unsigned int index)
{
    if (active_preset)
        ApplyLedPreset(pad, index, active_preset);
}
