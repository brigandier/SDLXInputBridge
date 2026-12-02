#pragma once

#include <SDL3/SDL_gamepad.h>

void ConfigureOnimushaFeedback(void);
bool OnimushaFeedbackActive(void);
void ConnectOnimushaFeedback(SDL_Gamepad *pad, unsigned int index, bool default_rgb);
void UpdateOnimushaFeedback(SDL_Gamepad *pad, unsigned int index, Uint64 now);
