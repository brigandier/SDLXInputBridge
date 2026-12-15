#pragma once

#include <SDL3/SDL_gamepad.h>

struct ControllerShortcuts {
    SDL_GamepadButton buttons[SDL_GAMEPAD_BUTTON_DPAD_RIGHT + 1];
    SDL_GamepadButton extra_buttons[SDL_GAMEPAD_BUTTON_DPAD_RIGHT + 1];
    SDL_GamepadAxis triggers[2];
    SDL_GamepadButton guide_button;
    SDL_GamepadButton screenshot_button;
    bool screenshot_down;
    bool guide_down;
};

void InitControllerShortcuts(struct ControllerShortcuts *shortcuts, SDL_Gamepad *pad);

static inline bool PollShortcutPress(SDL_Gamepad *pad, SDL_GamepadButton button, bool enabled, bool *was_down)
{
    const bool down = SDL_GetGamepadButton(pad, button);
    const bool pressed = enabled && down && !*was_down;
    *was_down = down;
    return pressed;
}

static inline bool PollScreenshotShortcut(struct ControllerShortcuts *shortcuts, SDL_Gamepad *pad, bool enabled)
{
    return shortcuts->screenshot_button != SDL_GAMEPAD_BUTTON_INVALID &&
        PollShortcutPress(pad, shortcuts->screenshot_button, enabled, &shortcuts->screenshot_down);
}

static inline bool PollOverlayShortcut(struct ControllerShortcuts *shortcuts, SDL_Gamepad *pad, bool enabled)
{
    return shortcuts->guide_button != SDL_GAMEPAD_BUTTON_INVALID &&
        PollShortcutPress(pad, shortcuts->guide_button, enabled, &shortcuts->guide_down);
}
