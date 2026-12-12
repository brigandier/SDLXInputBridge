#include "arcade_sdl.h"

bool ReadArcadeSDLInputs(SDL_Gamepad *pad, const SDL_GamepadAxis bindings[2],
    struct ArcadeTriggerSample *sample)
{
    if (!sample)
        return false;
    sample->axes[0] = sample->axes[1] = 0;
    sample->bindings[0] = sample->bindings[1] = ARCADE_AXIS_OFF;
    if (!bindings || !pad || !SDL_GamepadConnected(pad))
        return false;
    for (unsigned int logical = 0; logical < 2; ++logical) {
        if (bindings[logical] == SDL_GAMEPAD_AXIS_INVALID)
            continue;
        if (bindings[logical] != SDL_GAMEPAD_AXIS_LEFT_TRIGGER &&
            bindings[logical] != SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)
            return false;
    }
    for (unsigned int side = 0; side < 2; ++side) {
        const SDL_GamepadAxis axis = (SDL_GamepadAxis)(SDL_GAMEPAD_AXIS_LEFT_TRIGGER + side);
        if (!SDL_GamepadHasAxis(pad, axis))
            continue;
        const Sint16 pressure = SDL_GetGamepadAxis(pad, axis);
        sample->axes[side] = pressure <= 0 ? 0 :
            (uint16_t)((uint32_t)pressure * 65535u / 32767u);
        for (unsigned int logical = 0; logical < 2; ++logical)
            if (bindings[logical] == axis)
                sample->bindings[logical] = (enum ArcadeTriggerAxis)side;
    }
    return true;
}

enum ArcadeTriggerDevice ArcadeSDLDevice(SDL_Gamepad *pad)
{
    if (!pad || !SDL_GamepadConnected(pad))
        return ARCADE_NO_TRIGGERS;
    // Do not infer direct adaptive-trigger access from a Steam virtual identity.
    if (SDL_GetGamepadSteamHandle(pad))
        return ARCADE_NO_TRIGGERS;
    if (SDL_GetRealGamepadType(pad) == SDL_GAMEPAD_TYPE_PS5 &&
        SDL_GetGamepadVendor(pad) == 0x054c) {
        const Uint16 product = SDL_GetGamepadProduct(pad);
        if (product == 0x0ce6 || product == 0x0df2)
            return ARCADE_DUALSENSE;
    }
    if (SDL_GetBooleanProperty(SDL_GetGamepadProperties(pad),
        SDL_PROP_GAMEPAD_CAP_TRIGGER_RUMBLE_BOOLEAN, false))
        return ARCADE_IMPULSE;
    return ARCADE_NO_TRIGGERS;
}

bool SendArcadeSDLFrame(void *context, const struct ArcadeTriggerFrame *frame)
{
    SDL_Gamepad *pad = context;
    if (!frame || ArcadeSDLDevice(pad) != frame->device)
        return false;
    if (frame->device == ARCADE_IMPULSE)
        return SDL_RumbleGamepadTriggers(pad, frame->motors[0], frame->motors[1], frame->duration_ms);
    if (frame->device == ARCADE_DUALSENSE)
        return SDL_SendGamepadEffect(pad, frame->effect, sizeof(frame->effect));
    return false;
}
