#pragma once

#include <stdbool.h>
#include <windows.h>
#include <SDL3/SDL_gamepad.h>

#ifdef __cplusplus
extern "C" {
#endif
typedef float (*PilotCueReader)(unsigned int index, DWORD now);

// Under the bridge slot lock, register readers once before enabling any worker.
// Each reader runs on a controller thread. Read published state only, never SDL.
// Prime after loading player settings. Update returning true requests a rumble
// refresh, Send returning false requests SDL fallback. Release before slot reuse.
void EnablePilotHaptics(unsigned int low_percent);
void SetPilotCueReader(PilotCueReader reader);
void SetPilotBoostReader(PilotCueReader reader);
void SetPilotDriftReader(PilotCueReader reader);
void SetPilotNavigationReader(PilotCueReader reader);
void SetPilotPickupReader(PilotCueReader reader);
void PrimePilotHaptics(SDL_Gamepad *pad, unsigned int index);
bool UpdatePilotHaptics(unsigned int index, ULONGLONG now);
bool SendPilotHaptics(SDL_Gamepad *pad, unsigned int index, WORD low, WORD high);
void ReleasePilotHaptics(unsigned int index);
#ifdef __cplusplus
}
#endif
