#include "launcher_api.h"
#include "launcher_input.h"

DWORD WINAPI SDLXInputBridgeGetLauncherAbiVersion(void)
{
    return SDL_XINPUT_BRIDGE_LAUNCHER_ABI_V1;
}

enum LauncherFamily { PROFILE_NONE, PROFILE_XBOX, PROFILE_PLAYSTATION, PROFILE_NINTENDO, PROFILE_UNKNOWN };

static enum LauncherFamily PadProfile(const struct BridgeLauncherInput *input)
{
    switch (input->type) {
        case SDL_GAMEPAD_TYPE_XBOX360:
        case SDL_GAMEPAD_TYPE_XBOXONE:
            return PROFILE_XBOX;
        case SDL_GAMEPAD_TYPE_PS3:
        case SDL_GAMEPAD_TYPE_PS4:
        case SDL_GAMEPAD_TYPE_PS5:
            return PROFILE_PLAYSTATION;
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
        case SDL_GAMEPAD_TYPE_GAMECUBE:
            return PROFILE_NINTENDO;
        default:
            break;
    }
    switch (input->vendor) {
        case 0x054c: return PROFILE_PLAYSTATION;
        case 0x057e: return PROFILE_NINTENDO;
        case 0x045e: return PROFILE_XBOX;
        default: return PROFILE_UNKNOWN;
    }
}

static WORD NavigationButtons(XINPUT_GAMEPAD pad)
{
    const SHORT deadzone = 18000;
    WORD held = pad.wButtons;
    if (pad.sThumbLY > deadzone) held |= XINPUT_GAMEPAD_DPAD_UP;
    if (pad.sThumbLY < -deadzone) held |= XINPUT_GAMEPAD_DPAD_DOWN;
    if (pad.sThumbLX < -deadzone) held |= XINPUT_GAMEPAD_DPAD_LEFT;
    if (pad.sThumbLX > deadzone) held |= XINPUT_GAMEPAD_DPAD_RIGHT;
    return held;
}

/* Stable launcher protocol: family in the high word, held XInput buttons in the low word. */
DWORD WINAPI SDLXInputBridgeReadController(void)
{
    struct BridgeLauncherInput input;
    if (!ReadBridgeLauncherInput(&input))
        return 0;
    return ((DWORD)PadProfile(&input) << 16) | NavigationButtons(input.state);
}
