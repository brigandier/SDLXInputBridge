#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "persona5_feedback.h"
#include "persona5_battle.h"
#include "core/controller_led.h"
#include <SDL3/SDL_hints.h>

enum {
    PERSONA_LED_INTERVAL_MS = 50,
    PERSONA_LED_PULSE_MS = 2400,
    PERSONA_LED_MIN_PERCENT = 35
};

static const Uint32 base_color = 0xff0000;

// The bridge holds the controller slot lock while updating the light.
static bool persona5_feedback;
static bool battle_light_requested;
static Uint64 next_sample;
static Uint64 pulse_start;
static Uint32 last_color;
static unsigned int last_character;

static bool IsPersona5Royal(void)
{
    WCHAR path[1024];
    DWORD length = GetModuleFileNameW(NULL, path, ARRAYSIZE(path));
    if (!length || length >= ARRAYSIZE(path))
        return false;
    while (length && path[length - 1] != L'\\')
        --length;
    return lstrcmpiW(path + length, L"P5R.exe") == 0;
}

void ConfigurePersona5Input(void)
{
    persona5_feedback = IsPersona5Royal();
    if (persona5_feedback) {
        // Steam's emulated controller can appear through these Windows input APIs.
        SDL_SetHintWithPriority(SDL_HINT_JOYSTICK_WGI, "1", SDL_HINT_OVERRIDE);
        SDL_SetHintWithPriority(SDL_HINT_JOYSTICK_RAWINPUT, "1", SDL_HINT_OVERRIDE);
    }
}

bool Persona5FeedbackActive(void)
{
    return persona5_feedback;
}

void SetPersona5PlayerLight(SDL_Gamepad *pad, unsigned int index)
{
    if (!persona5_feedback || index != 0)
        return;

    battle_light_requested = GamepadHasRgbLed(pad);
    if (!battle_light_requested)
        return;

    next_sample = 0;
    last_character = 0;
    last_color = SDL_SetGamepadLED(pad, 255, 0, 0) ? base_color : 0xffffffffu;
}

bool Persona5ShouldObserveBattle(void)
{
    return battle_light_requested && !Persona5BattleObserverAttempted();
}

void UpdatePersona5PlayerLight(SDL_Gamepad *pad, unsigned int index, Uint64 now)
{
    if (index != 0 || !battle_light_requested || now < next_sample)
        return;
    next_sample = now + PERSONA_LED_INTERVAL_MS;

    static const Uint32 character_colors[] = {
        [1] = 0xff2b13,  // Joker
        [2] = 0xf8e63c,  // Ryuji
        [3] = 0x0075d5,  // Morgana
        [4] = 0xfe98c7,  // Ann
        [5] = 0x3ae0fa,  // Yusuke
        [6] = 0xffffff,  // Makoto
        [7] = 0xd784fa,  // Haru
        [9] = 0x808080,  // Akechi
        [10] = 0x5e70ff  // Violet
    };

    const unsigned int character = Persona5CommandCharacter();
    Uint32 color = base_color;
    unsigned int brightness = 100;
    if (character < SDL_arraysize(character_colors) && character_colors[character]) {
        color = character_colors[character];
        if (character != last_character)
            pulse_start = now;
        const unsigned int half = PERSONA_LED_PULSE_MS / 2;
        const unsigned int phase = (unsigned int)((now - pulse_start) % PERSONA_LED_PULSE_MS);
        const unsigned int distance = phase <= half ? phase : PERSONA_LED_PULSE_MS - phase;
        brightness -= distance * (100 - PERSONA_LED_MIN_PERCENT) / half;
    }
    last_character = character;

    const Uint8 red = (Uint8)(((color >> 16) & 255) * brightness / 100);
    const Uint8 green = (Uint8)(((color >> 8) & 255) * brightness / 100);
    const Uint8 blue = (Uint8)((color & 255) * brightness / 100);
    const Uint32 rgb = (Uint32)red << 16 | (Uint32)green << 8 | blue;
    if (rgb != last_color && SDL_SetGamepadLED(pad, red, green, blue))
        last_color = rgb;
}
