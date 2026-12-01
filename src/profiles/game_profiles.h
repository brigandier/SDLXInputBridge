#pragma once

#include <SDL3/SDL_gamepad.h>

enum ProfileRumbleGain {
    PROFILE_RUMBLE_DEFAULT = 0,
    PROFILE_RUMBLE_STRONG = 1,
    PROFILE_RUMBLE_MILD = 4
};

struct ProfileRumbleSettings {
    enum ProfileRumbleGain gain;
    bool use_steam_identity;
};

typedef void (*ProfileReadAction)(void);

#ifdef __cplusplus
extern "C" {
#endif

#ifdef XINPUT_BRIDGE_GAME_PROFILES
const wchar_t *GameProfileSettingsSection(void);
bool GameProfileUsesNativeInput(void);
void GameProfileConfigureInput(void);
void GameProfileControllerConnected(SDL_Gamepad *pad, unsigned int index, bool default_rgb);
struct ProfileRumbleSettings GameProfileRumbleSettings(unsigned int index);
bool GameProfilePrefersSteamHotkey(void);
#else
static inline const wchar_t *GameProfileSettingsSection(void) { return NULL; }
static inline bool GameProfileUsesNativeInput(void) { return false; }
static inline void GameProfileConfigureInput(void) {}
static inline void GameProfileControllerConnected(SDL_Gamepad *pad, unsigned int index, bool default_rgb)
{
    (void)pad;
    (void)index;
    (void)default_rgb;
}
static inline struct ProfileRumbleSettings GameProfileRumbleSettings(unsigned int index)
{
    (void)index;
    const struct ProfileRumbleSettings settings = {PROFILE_RUMBLE_DEFAULT, false};
    return settings;
}
static inline bool GameProfilePrefersSteamHotkey(void) { return false; }
#endif

#ifdef XINPUT_BRIDGE_PROFILE_FEEDBACK
void GameProfileUpdateFeedback(SDL_Gamepad *pad, unsigned int index, Uint64 now);
#else
static inline void GameProfileUpdateFeedback(SDL_Gamepad *pad, unsigned int index, Uint64 now)
{
    (void)pad;
    (void)index;
    (void)now;
}
#endif

// The bridge collects this action with the slot locked and runs it after unlocking.
#ifdef XINPUT_BRIDGE_PROFILE_READ_ACTION
ProfileReadAction GameProfileReadAction(SDL_Gamepad *pad);
#else
static inline ProfileReadAction GameProfileReadAction(SDL_Gamepad *pad)
{
    (void)pad;
    return NULL;
}
#endif

#ifdef __cplusplus
}
#endif
