#ifndef SDL_XINPUT_BRIDGE_TRANSFORMED_INPUT_H
#define SDL_XINPUT_BRIDGE_TRANSFORMED_INPUT_H

#include <stdbool.h>
#include <SDL3/SDL_gamepad.h>

#ifdef __cplusplus
extern "C" {
#endif
void AttachTransformedProfile(void);
bool TransformedProfileActive(void);
bool TransformedUsesNativeInput(void);
void ConfigureTransformedController(SDL_Gamepad *pad, int index, bool default_rgb);
#ifdef __cplusplus
}
#endif

#endif
