#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

/* Major changes break the packed report contract. Minor changes are additive. */
#define SDL_XINPUT_BRIDGE_LAUNCHER_ABI_V1 0x00010000UL

#ifdef __cplusplus
extern "C" {
#endif

DWORD WINAPI SDLXInputBridgeGetLauncherAbiVersion(void);
DWORD WINAPI SDLXInputBridgeReadController(void);

#ifdef __cplusplus
}
#endif
