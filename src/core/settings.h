#pragma once

#include "profiles/game_profiles.h"

#ifdef __cplusplus
extern "C" {
#endif

void LoadBridgeSettings(void);
bool BridgeHapticFeedbackEnabled(void);
unsigned int BridgeHapticLowPercent(void);
const wchar_t *BridgeSettingsPath(void);
void SetDefaultBridgePlayerLed(SDL_Gamepad *pad, unsigned int index, bool default_rgb);
bool LoadBridgePlayerSettings(SDL_Gamepad *pad, unsigned int index);
void ApplyBridgePlayerLedOverride(SDL_Gamepad *pad, unsigned int index);
unsigned int BridgeRumblePercent(unsigned int index);
enum ProfileRumbleGain BridgeDualSenseRumbleGain(enum ProfileRumbleGain fallback);
struct BridgeBindings {
    SDL_GamepadButton buttons[SDL_GAMEPAD_BUTTON_DPAD_RIGHT + 1];
    SDL_GamepadButton extra_buttons[SDL_GAMEPAD_BUTTON_DPAD_RIGHT + 1];
    SDL_GamepadButton screenshot;
    SDL_GamepadAxis triggers[2];
};

struct BridgeBindings ReadBridgeBindings(SDL_Gamepad *pad);

bool BridgeScreenshotEnabled(void);
bool BridgeSteamOverlayEnabled(void);
const wchar_t *BridgeScreenshotDirectory(void);

#ifdef __cplusplus
}
#endif
