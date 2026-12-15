#include "controller_shortcuts.h"
#include "core/settings.h"

static SDL_GamepadButton DedicatedScreenshotButton(SDL_Gamepad *pad, SDL_GamepadType type, bool steam_managed)
{
    const bool nintendo_capture = type == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO ||
        type == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT ||
        type == SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR;
    const bool xbox_share = type == SDL_GAMEPAD_TYPE_XBOXONE && SDL_GetGamepadVendor(pad) == 0x045e;
    if ((nintendo_capture || xbox_share) && !steam_managed &&
        SDL_GamepadHasButton(pad, SDL_GAMEPAD_BUTTON_MISC1))
        return SDL_GAMEPAD_BUTTON_MISC1;
    return SDL_GAMEPAD_BUTTON_INVALID;
}

void InitControllerShortcuts(struct ControllerShortcuts *shortcuts, SDL_Gamepad *pad)
{
    const SDL_GamepadType type = SDL_GetRealGamepadType(pad);
    const bool steam_managed = SDL_GetGamepadSteamHandle(pad) != 0;
    const bool has_playstation_touchpad =
        (type == SDL_GAMEPAD_TYPE_PS4 || type == SDL_GAMEPAD_TYPE_PS5) &&
        SDL_GamepadHasButton(pad, SDL_GAMEPAD_BUTTON_TOUCHPAD);
    const struct BridgeBindings bindings = ReadBridgeBindings(pad);
    shortcuts->triggers[0] = bindings.triggers[0];
    shortcuts->triggers[1] = bindings.triggers[1];
    for (int i = 0; i <= SDL_GAMEPAD_BUTTON_DPAD_RIGHT; ++i) {
        const SDL_GamepadButton binding = bindings.buttons[i];
        const SDL_GamepadButton fallback = i == SDL_GAMEPAD_BUTTON_BACK && has_playstation_touchpad ?
            SDL_GAMEPAD_BUTTON_TOUCHPAD : (SDL_GamepadButton)i;
        shortcuts->buttons[i] = binding == SDL_GAMEPAD_BUTTON_INVALID ||
            (binding != SDL_GAMEPAD_BUTTON_COUNT && SDL_GamepadHasButton(pad, binding)) ? binding : fallback;
        const SDL_GamepadButton extra = bindings.extra_buttons[i];
        shortcuts->extra_buttons[i] = shortcuts->buttons[i] != SDL_GAMEPAD_BUTTON_INVALID &&
            extra != SDL_GAMEPAD_BUTTON_INVALID && extra != SDL_GAMEPAD_BUTTON_COUNT &&
            extra != shortcuts->buttons[i] && SDL_GamepadHasButton(pad, extra) ?
            extra : SDL_GAMEPAD_BUTTON_INVALID;
    }

    SDL_GamepadButton guide = shortcuts->buttons[SDL_GAMEPAD_BUTTON_GUIDE];
    shortcuts->buttons[SDL_GAMEPAD_BUTTON_GUIDE] = SDL_GAMEPAD_BUTTON_INVALID;
    if (!BridgeSteamOverlayEnabled() || steam_managed || guide == SDL_GAMEPAD_BUTTON_INVALID || !SDL_GamepadHasButton(pad, guide))
        guide = SDL_GAMEPAD_BUTTON_INVALID;

    SDL_GamepadButton capture = bindings.screenshot;
    if (capture == SDL_GAMEPAD_BUTTON_COUNT)
        capture = has_playstation_touchpad ? SDL_GAMEPAD_BUTTON_BACK : DedicatedScreenshotButton(pad, type, steam_managed);
    if (!BridgeScreenshotEnabled() || capture == SDL_GAMEPAD_BUTTON_INVALID || !SDL_GamepadHasButton(pad, capture))
        capture = SDL_GAMEPAD_BUTTON_INVALID;

    // Game inputs take precedence if a shortcut shares their physical button.
    for (int i = 0; i <= SDL_GAMEPAD_BUTTON_DPAD_RIGHT; ++i) {
        if (shortcuts->buttons[i] == capture || shortcuts->extra_buttons[i] == capture)
            capture = SDL_GAMEPAD_BUTTON_INVALID;
        if (shortcuts->buttons[i] == guide || shortcuts->extra_buttons[i] == guide)
            guide = SDL_GAMEPAD_BUTTON_INVALID;
    }
    if (capture == guide)
        capture = SDL_GAMEPAD_BUTTON_INVALID;

    shortcuts->screenshot_button = capture;
    shortcuts->guide_button = guide;
    shortcuts->screenshot_down = capture != SDL_GAMEPAD_BUTTON_INVALID && SDL_GetGamepadButton(pad, capture);
    shortcuts->guide_down = guide != SDL_GAMEPAD_BUTTON_INVALID && SDL_GetGamepadButton(pad, guide);
}
