#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <Xinput.h>
#include <stdbool.h>
#include <SDL3/SDL_gamepad.h>

struct BridgeLauncherInput {
    XINPUT_GAMEPAD state;
    SDL_GamepadType type;
    Uint16 vendor;
};

bool ReadBridgeLauncherInput(struct BridgeLauncherInput *input);
