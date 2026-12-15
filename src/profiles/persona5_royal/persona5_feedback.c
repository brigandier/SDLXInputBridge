#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "persona5_feedback.h"
#include "persona5_battle.h"
#include "persona5_world.h"
#include "core/controller_led.h"
#include <string.h>
#include <SDL3/SDL_hints.h>

enum {
    PERSONA_LED_INTERVAL_MS = 50,
    PERSONA_WORLD_INTERVAL_MS = 250,
    PERSONA_LED_PULSE_MS = 2400,
    PERSONA_FUTABA_RGB = 0xb1ff63,
    PERSONA_REAPER_RGB = 0xa00016,
    PERSONA_MEMENTOS_ALERT_RGB = 0xc064ff,
    PERSONA_VICTORY_RGB = 0xffc125,
    PERSONA_HOLD_UP_BRIGHTNESS = 32,
    PERSONA_LED_MIN_PERCENT = 24,
    PERSONA_LED_MAX_PERCENT = 72,
    PERSONA_PALACE_FLASH_STEP_MS = 200,
    PERSONA_FUSION_CUE_MS = 600,
    PERSONA_SHOWTIME_COLOR_MS = 450,
    PERSONA_SHOWTIME_DURATION_MS = 1800
};

// The bridge holds the controller slot lock while updating the light.
static bool persona5_feedback;
static bool battle_light_requested;
static Uint64 next_sample;
static Uint64 next_world_sample;
static struct Persona5WorldFeedback world;
static Uint64 palace_alert_start;
static Uint64 fusion_cue_start;
static Uint64 reaper_cue_start;
static Uint64 pulse_start;
static Uint32 last_color;
static unsigned int last_character;
static unsigned int showtime_pair;
static Uint64 showtime_start;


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
    next_world_sample = 0;
    world = (struct Persona5WorldFeedback){.rgb = PERSONA5_DEFAULT_RGB};
    fusion_cue_start = 0;
    last_character = 0;
    showtime_pair = 0;
    last_color = SetBridgeControllerLed(pad, 255, 0, 0) ? PERSONA5_DEFAULT_RGB : 0xffffffffu;
}

bool Persona5ShouldObserveBattle(void)
{
    return battle_light_requested && !Persona5BattleObserverAttempted();
}

static unsigned int PulseBrightness(Uint64 elapsed)
{
    const unsigned int half = PERSONA_LED_PULSE_MS / 2;
    const unsigned int phase = (unsigned int)(elapsed % PERSONA_LED_PULSE_MS);
    const unsigned int distance = phase <= half ? phase : PERSONA_LED_PULSE_MS - phase;
    return PERSONA_LED_MAX_PERCENT - distance * (PERSONA_LED_MAX_PERCENT - PERSONA_LED_MIN_PERCENT) / half;
}

static Uint32 BlendColor(Uint32 from, Uint32 to, unsigned int percent)
{
    Uint32 color = 0;
    for (unsigned int shift = 0; shift < 24; shift += 8) {
        const Uint32 start = (from >> shift) & 255;
        const Uint32 end = (to >> shift) & 255;
        color |= ((start * (100 - percent) + end * percent) / 100) << shift;
    }
    return color;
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

    const struct Persona5BattleFeedback battle = Persona5ReadBattleFeedback();
    if (battle.active) {
        next_world_sample = 0;
        world.palace_alert = false;
        world.reaper_nearby = false;
    } else if (now >= next_world_sample) {
        const struct Persona5WorldFeedback previous = world;
        world = Persona5ReadWorldFeedback();
        if (world.palace_alert && !previous.palace_alert)
            palace_alert_start = now;
        if (world.reaper_nearby && !previous.reaper_nearby)
            reaper_cue_start = now;
        if (world.fusion_warning && (!previous.fusion_warning || world.mementos != previous.mementos))
            fusion_cue_start = now;
        next_world_sample = now + PERSONA_WORLD_INTERVAL_MS;
    }

    Uint32 color = battle.active ? PERSONA5_DEFAULT_RGB : world.rgb;
    unsigned int brightness = 100;
    if (!battle.active && world.reaper_nearby) {
        color = PERSONA_REAPER_RGB;
        brightness = PulseBrightness(now - reaper_cue_start);
    } else if (!battle.active && world.fusion_warning && world.mementos) {
        color = PERSONA_MEMENTOS_ALERT_RGB;
        brightness = PulseBrightness(now - fusion_cue_start);
    } else if (!battle.active && world.fusion_warning && now - fusion_cue_start < PERSONA_FUSION_CUE_MS) {
        color = PERSONA5_FUSION_WARNING_RGB;
    } else if (world.palace_alert) {
        static const Uint32 flashes[] = {
            0xd00000, 0x380000, 0xd00000, 0x380000,
            0x0040d0, 0x001038, 0x0040d0, 0x001038
        };
        const Uint64 step = (now - palace_alert_start) / PERSONA_PALACE_FLASH_STEP_MS;
        color = flashes[step % SDL_arraysize(flashes)];
    }
    if (!battle.active || battle.showtime_ending || (!battle.showtime_pair && battle.character)) {
        showtime_pair = 0;
    } else if (battle.showtime_pair && battle.showtime_pair != showtime_pair) {
        showtime_pair = battle.showtime_pair;
        showtime_start = now;
    }

    unsigned int character = battle.character;
    const Uint64 showtime_elapsed = now - showtime_start;
    if (battle.all_out_impact) {
        color = 0xffffff;
        brightness = PERSONA_LED_MAX_PERCENT;
        character = 0;
    } else if (battle.victory) {
        color = PERSONA_VICTORY_RGB;
        brightness = PERSONA_LED_MAX_PERCENT;
        character = 0;
    } else if (battle.hold_up_wait) {
        color = 0xffffff;
        brightness = PERSONA_HOLD_UP_BRIGHTNESS;
        character = 0;
    } else if (showtime_pair && showtime_elapsed < PERSONA_SHOWTIME_DURATION_MS) {
        const bool second = (showtime_elapsed / PERSONA_SHOWTIME_COLOR_MS) % 2 != 0;
        const unsigned int member = second ? (showtime_pair & 15) : (showtime_pair >> 4);
        color = character_colors[member];
        brightness = PERSONA_LED_MAX_PERCENT;
        character = 0;
    } else if (battle.futaba_flash) {
        color = PERSONA_FUTABA_RGB;
        brightness = PERSONA_LED_MAX_PERCENT;
        character = 0;
    } else if (battle.baton_pair) {
        const unsigned int from = battle.baton_pair >> 4;
        const unsigned int to = battle.baton_pair & 15;
        color = BlendColor(character_colors[from], character_colors[to], battle.baton_percent);
        brightness = PERSONA_LED_MAX_PERCENT;
        character = 0;
    } else if (battle.weakness_color) {
        color = battle.weakness_color;
        brightness = PERSONA_LED_MAX_PERCENT;
        character = 0;
    } else if (battle.opening) {
        color = battle.opening == PERSONA5_PARTY_AMBUSH ? 0xff300e : 0xffbf00;
        brightness = PERSONA_LED_MAX_PERCENT;
    } else if (character < SDL_arraysize(character_colors) && character_colors[character]) {
        color = character_colors[character];
        if (character != last_character)
            pulse_start = now;
        brightness = PulseBrightness(now - pulse_start);
    }
    last_character = character;

    const Uint8 red = (Uint8)(((color >> 16) & 255) * brightness / 100);
    const Uint8 green = (Uint8)(((color >> 8) & 255) * brightness / 100);
    const Uint8 blue = (Uint8)((color & 255) * brightness / 100);
    const Uint32 rgb = (Uint32)red << 16 | (Uint32)green << 8 | blue;
    if (rgb != last_color && SetBridgeControllerLed(pad, red, green, blue))
        last_color = rgb;
}
