#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <SDL3/SDL_gamepad.h>

bool BridgeHasController(uint16_t vendor, uint16_t product);
SDL_GamepadType BridgeControllerType(unsigned int index);
#ifdef XINPUT_BRIDGE_AWAY_OUT
bool BridgeHasOnlyPlayStationControllers(void);
#endif
