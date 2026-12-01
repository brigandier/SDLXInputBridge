#pragma once

#include <SDL3/SDL_gamepad.h>

void ConfigurePersona5Input(void);
bool Persona5FeedbackActive(void);
void SetPersona5PlayerLight(SDL_Gamepad *pad, unsigned int index);
bool Persona5ShouldObserveBattle(void);
void UpdatePersona5PlayerLight(SDL_Gamepad *pad, unsigned int index, Uint64 now);
