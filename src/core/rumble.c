#define WIN32_LEAN_AND_MEAN
#include "rumble.h"
#ifdef XINPUT_BRIDGE_PILOT_HAPTICS
#include "feedback/pilot_haptics.h"
#endif
#include "settings.h"

enum { RUMBLE_DURATION_MS = 3000, RUMBLE_REFRESH_MS = 2000, RUMBLE_RETRY_MS = 100, RUMBLE_RETRIES = 3 };

bool CanRumbleGamepad(SDL_Gamepad *pad)
{
    return SDL_GetBooleanProperty(SDL_GetGamepadProperties(pad),
        SDL_PROP_GAMEPAD_CAP_RUMBLE_BOOLEAN, false);
}

static bool IsDualSense(SDL_Gamepad *pad, bool use_steam_identity)
{
    if (SDL_GetRealGamepadType(pad) == SDL_GAMEPAD_TYPE_PS5)
        return true;
    // Steam may report a generic virtual model while retaining the hardware IDs.
    if (!use_steam_identity || !SDL_GetGamepadSteamHandle(pad) || SDL_GetGamepadVendor(pad) != 0x054c)
        return false;
    const Uint16 product = SDL_GetGamepadProduct(pad);
    return product == 0x0ce6 || product == 0x0df2;
}

static WORD ScaleRumble(WORD motor, unsigned int percent)
{
    const DWORD strength = (motor * percent + 50u) / 100u;
    return strength > 65535u ? 65535u : (WORD)strength;
}

void ApplyGamepadRumble(SDL_Gamepad *pad, unsigned int index, struct RumbleState *state,
    bool active, ULONGLONG now)
{
    state->refresh_at = 0;
    if (!CanRumbleGamepad(pad))
        return;

    WORD low = active ? state->requested.wLeftMotorSpeed : 0;
    WORD high = active ? state->requested.wRightMotorSpeed : 0;
    if (low || high) {
        struct ProfileRumbleSettings settings = GameProfileRumbleSettings(index);
#ifdef XINPUT_BRIDGE_DUALSENSE_RUMBLE
        settings.gain = PROFILE_RUMBLE_STRONG;
#endif
        settings.gain = BridgeDualSenseRumbleGain(settings.gain);
        if (settings.gain != PROFILE_RUMBLE_DEFAULT && IsDualSense(pad, settings.use_steam_identity))
            BoostControllerRumble(&low, &high, (DWORD)settings.gain * 65535u);
    }
    const unsigned int percent = BridgeRumblePercent(index);
    low = ScaleRumble(low, percent);
    high = ScaleRumble(high, percent);
    const bool playing = low || high;
#ifdef XINPUT_BRIDGE_PILOT_HAPTICS
    if (SendPilotHaptics(pad, index, low, high))
        return;
#endif
    if (SDL_RumbleGamepad(pad, low, high, playing ? RUMBLE_DURATION_MS : 0)) {
        state->retries = 0;
        if (playing)
            state->refresh_at = now + RUMBLE_REFRESH_MS;
    } else if (state->retries < RUMBLE_RETRIES) {
        // A failed write (including stop) must not be cached as delivered.
        ++state->retries;
        state->refresh_at = now + RUMBLE_RETRY_MS;
    }
}

void SetGamepadRumble(SDL_Gamepad *pad, unsigned int index, struct RumbleState *state,
    const XINPUT_VIBRATION *requested, bool active)
{
    if (requested->wLeftMotorSpeed == state->requested.wLeftMotorSpeed &&
        requested->wRightMotorSpeed == state->requested.wRightMotorSpeed)
        return;
    state->retries = 0;
    state->requested = *requested;
    if (active)
        ApplyGamepadRumble(pad, index, state, true, GetTickCount64());
}
