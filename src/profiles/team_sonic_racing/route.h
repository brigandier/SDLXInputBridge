#pragma once

#include <windows.h>
#include <stdint.h>
#include <xinput.h>

enum Operation { State, Caps, Rumble };
void AttachTeamSonicXInput(void);
int TsrProfileActive(void);
void TsrProviderEntry(unsigned op);
DWORD SdlSlotState(DWORD, XINPUT_STATE *);
DWORD SdlSlotCaps(DWORD, DWORD, XINPUT_CAPABILITIES *);
DWORD SdlSlotRumble(DWORD, XINPUT_VIBRATION *);
DWORD BridgeControllerMask(uint16_t vendor, uint16_t product);
