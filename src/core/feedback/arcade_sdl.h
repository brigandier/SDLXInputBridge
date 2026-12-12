#pragma once

#include "arcade_triggers.h"
#include <SDL3/SDL_gamepad.h>

enum ArcadeTriggerDevice ArcadeSDLDevice(SDL_Gamepad *pad);
bool ReadArcadeSDLInputs(SDL_Gamepad *pad, const SDL_GamepadAxis bindings[2],
    struct ArcadeTriggerSample *sample);
bool SendArcadeSDLFrame(void *pad, const struct ArcadeTriggerFrame *frame);
