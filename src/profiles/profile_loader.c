#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#include "game_profiles.h"
#ifdef XINPUT_BRIDGE_TEAM_SONIC_RACING
#include "team_sonic_racing/route.h"
#endif
#ifdef XINPUT_BRIDGE_ONIMUSHA_WARLORDS
#include "onimusha_warlords/onimusha_feedback.h"
#endif
#ifdef XINPUT_BRIDGE_AWAY_OUT
#include "away_out/away_out_icons.h"
#endif
#ifdef XINPUT_BRIDGE_TRANSFORMED
#include "transformed/transformed_input.h"
#endif
#ifdef XINPUT_BRIDGE_RESIDENT_EVIL_0
#include "resident_evil_0/re0_feedback.h"
#endif
#ifdef XINPUT_BRIDGE_PERSONA5_ROYAL
#include "persona5_royal/persona5_feedback.h"
#include "persona5_royal/persona5_battle.h"
#endif
#ifdef XINPUT_BRIDGE_PERSONA5_AUTOFIND
#include "persona5_royal/persona5_autofind.h"
#endif

#if defined(XINPUT_BRIDGE_TRANSFORMED) || defined(XINPUT_BRIDGE_TEAM_SONIC_RACING)
BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID reserved)
{
    (void)module;
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
#ifdef XINPUT_BRIDGE_TRANSFORMED
        AttachTransformedProfile();
#endif
#ifdef XINPUT_BRIDGE_TEAM_SONIC_RACING
        AttachTeamSonicXInput();
#endif
    }
    return TRUE;
}
#endif

const wchar_t *GameProfileSettingsSection(void)
{
    static const struct {
        const wchar_t *executable;
        const wchar_t *section;
    } profiles[] = {
#include "profile_settings.inc"
    };

    wchar_t path[1024];
    const DWORD length = GetModuleFileNameW(NULL, path, ARRAYSIZE(path));
    if (!length || length >= ARRAYSIZE(path))
        return NULL;
    const wchar_t *name = wcsrchr(path, L'\\');
    name = name ? name + 1 : path;
    for (size_t i = 0; i < ARRAYSIZE(profiles); ++i) {
        if (lstrcmpiW(name, profiles[i].executable) != 0)
            continue;
#ifdef XINPUT_BRIDGE_ONIMUSHA_WARLORDS
        if (lstrcmpW(profiles[i].section, L"onimusha-warlords") == 0 && !OnimushaFeedbackActive())
            continue;
#endif
        return profiles[i].section;
    }
    return NULL;
}

bool GameProfileUsesNativeInput(void)
{
#ifdef XINPUT_BRIDGE_TRANSFORMED
    return TransformedUsesNativeInput();
#else
    return false;
#endif
}

void GameProfileConfigureInput(void)
{
#ifdef XINPUT_BRIDGE_ONIMUSHA_WARLORDS
    ConfigureOnimushaFeedback();
#endif
#ifdef XINPUT_BRIDGE_PERSONA5_ROYAL
    ConfigurePersona5Input();
#endif
#ifdef XINPUT_BRIDGE_RESIDENT_EVIL_0
    ConfigureResidentEvil0Feedback();
#endif
}

void GameProfileControllerConnected(SDL_Gamepad *pad, unsigned int index, bool default_rgb)
{
#ifdef XINPUT_BRIDGE_ONIMUSHA_WARLORDS
    ConnectOnimushaFeedback(pad, index, default_rgb);
#endif
#ifdef XINPUT_BRIDGE_PERSONA5_ROYAL
    if (default_rgb)
        SetPersona5PlayerLight(pad, index);
#endif
#ifdef XINPUT_BRIDGE_TRANSFORMED
    ConfigureTransformedController(pad, index, default_rgb);
#endif
#ifdef XINPUT_BRIDGE_RESIDENT_EVIL_0
    ConnectResidentEvil0Feedback(pad, index);
#endif
}

#ifdef XINPUT_BRIDGE_PROFILE_FEEDBACK
void GameProfileUpdateFeedback(SDL_Gamepad *pad, unsigned int index, Uint64 now)
{
#ifdef XINPUT_BRIDGE_ONIMUSHA_WARLORDS
    UpdateOnimushaFeedback(pad, index, now);
#endif
#ifdef XINPUT_BRIDGE_RESIDENT_EVIL_0
    UpdateResidentEvil0Feedback(pad, index, now);
#endif
#ifdef XINPUT_BRIDGE_PERSONA5_ROYAL
    UpdatePersona5PlayerLight(pad, index, now);
#endif
}
#endif

struct ProfileRumbleSettings GameProfileRumbleSettings(unsigned int index)
{
#ifdef XINPUT_BRIDGE_PERSONA5_ROYAL
    if (Persona5FeedbackActive()) {
        const enum ProfileRumbleGain gain = index == 0 ? PROFILE_RUMBLE_MILD : PROFILE_RUMBLE_DEFAULT;
        return (struct ProfileRumbleSettings){gain, true};
    }
#else
    (void)index;
#endif
#ifdef XINPUT_BRIDGE_TRANSFORMED
    if (TransformedProfileActive())
        return (struct ProfileRumbleSettings){PROFILE_RUMBLE_STRONG, false};
#endif
    return (struct ProfileRumbleSettings){PROFILE_RUMBLE_DEFAULT, false};
}

bool GameProfilePrefersSteamHotkey(void)
{
#ifdef XINPUT_BRIDGE_TRANSFORMED
    return TransformedProfileActive();
#else
    return false;
#endif
}

#ifdef XINPUT_BRIDGE_PROFILE_READ_ACTION
ProfileReadAction GameProfileReadAction(SDL_Gamepad *pad)
{
#ifdef XINPUT_BRIDGE_AWAY_OUT
    if (AwayOutShouldEnableIcons())
        return EnableAwayOutIcons;
#endif
#ifdef XINPUT_BRIDGE_PERSONA5_AUTOFIND
    if (Persona5ShouldEnableAutoFind(pad))
        return EnablePersona5AutoFind;
#endif
#ifdef XINPUT_BRIDGE_PERSONA5_ROYAL
    if (Persona5ShouldObserveBattle())
        return EnablePersona5BattleObserver;
#endif
    (void)pad;
    return NULL;
}
#endif
