#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#include "led_presets.h"
#include "core/controller_led.h"

const struct LedPreset sonic_cyan_led = {{{0, 204, 238}}, false, true};
const struct LedPreset racing_player_leds = {
    {{0, 204, 238}, {255, 0, 255}, {255, 221, 0}, {0, 255, 0}}, true, false
};
static const struct LedPreset team_sonic_player_leds = {
    {{54, 156, 239}, {102, 196, 64}, {244, 196, 48}, {230, 69, 69}}, true, false
};
static const struct LedPreset sonic4_coop_led = {
    {{0, 204, 238}, {255, 178, 82}}, true, false, 2
};

// Fixed RGB defaults belong in this shared catalogue.
static const struct {
    const wchar_t *executable;
    const struct LedPreset *preset;
} shared_led_presets[] = {
    {L"Sonic & SEGA All-Stars Racing.exe", &racing_player_leds},
    {L"GameApp_PcDx11_x64Final.exe", &team_sonic_player_leds},
    {L"Sonic_vis.exe", &sonic_cyan_led},
    {L"Sonic_xp.exe", &sonic_cyan_led},
    {L"Sonic.exe", &sonic4_coop_led}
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
    if (index >= 4 || (preset->player_count && index >= preset->player_count))
        return;
    if ((preset->per_player || index == 0 || (preset->all_dualsense_slots &&
            SDL_GetRealGamepadType(pad) == SDL_GAMEPAD_TYPE_PS5)))
    {
        const Uint8 *rgb = preset->colors[preset->per_player ? index : 0];
        SetBridgeControllerLed(pad, rgb[0], rgb[1], rgb[2]);
    }
}

void ApplySharedLedPreset(SDL_Gamepad *pad, unsigned int index)
{
    if (active_preset)
        ApplyLedPreset(pad, index, active_preset);
}
