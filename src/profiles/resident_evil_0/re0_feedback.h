#pragma once

#include <SDL3/SDL_gamepad.h>

void ConfigureResidentEvil0Feedback(void);
void ConnectResidentEvil0Feedback(SDL_Gamepad *pad, unsigned int index);
void UpdateResidentEvil0Feedback(SDL_Gamepad *pad, unsigned int index, Uint64 now);
