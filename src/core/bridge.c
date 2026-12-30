#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <Xinput.h>
#include <stdbool.h>
#include "xinput/system_library.h"
#include "shortcuts/controller_shortcuts.h"
#include "shortcuts/screenshots.h"
#include "shortcuts/steam_overlay.h"
#include "community_gamepads.h"
#include "controller_led.h"
#include "controller_slots.h"
#include "rumble.h"
#ifdef XINPUT_BRIDGE_PILOT_HAPTICS
#include "feedback/pilot_haptics.h"
#endif
#include "settings.h"
#ifdef XINPUT_BRIDGE_SONIC4_LAUNCHER
#include "launcher_input.h"
#endif
#ifdef XINPUT_BRIDGE_TEAM_SONIC_RACING
#include "profiles/team_sonic_racing/route.h"
#endif
#include "profiles/game_profiles.h"
#include "profiles/led_presets/led_presets.h"
#include <SDL3/SDL.h>
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>

#ifdef XINPUT_BRIDGE_ALLSTARS2010
#include "feedback/arcade_triggers.h"
#endif

enum { DISCOVERY_PERIOD_MS = 200 };

static const WORD button_masks[] = {
    [SDL_GAMEPAD_BUTTON_SOUTH] = XINPUT_GAMEPAD_A,
    [SDL_GAMEPAD_BUTTON_EAST] = XINPUT_GAMEPAD_B,
    [SDL_GAMEPAD_BUTTON_WEST] = XINPUT_GAMEPAD_X,
    [SDL_GAMEPAD_BUTTON_NORTH] = XINPUT_GAMEPAD_Y,
    [SDL_GAMEPAD_BUTTON_BACK] = XINPUT_GAMEPAD_BACK,
    [SDL_GAMEPAD_BUTTON_START] = XINPUT_GAMEPAD_START,
    [SDL_GAMEPAD_BUTTON_LEFT_STICK] = XINPUT_GAMEPAD_LEFT_THUMB,
    [SDL_GAMEPAD_BUTTON_RIGHT_STICK] = XINPUT_GAMEPAD_RIGHT_THUMB,
    [SDL_GAMEPAD_BUTTON_LEFT_SHOULDER] = XINPUT_GAMEPAD_LEFT_SHOULDER,
    [SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER] = XINPUT_GAMEPAD_RIGHT_SHOULDER,
    [SDL_GAMEPAD_BUTTON_DPAD_UP] = XINPUT_GAMEPAD_DPAD_UP,
    [SDL_GAMEPAD_BUTTON_DPAD_DOWN] = XINPUT_GAMEPAD_DPAD_DOWN,
    [SDL_GAMEPAD_BUTTON_DPAD_LEFT] = XINPUT_GAMEPAD_DPAD_LEFT,
    [SDL_GAMEPAD_BUTTON_DPAD_RIGHT] = XINPUT_GAMEPAD_DPAD_RIGHT
};

typedef DWORD (WINAPI *NativeState)(DWORD, XINPUT_STATE *);
typedef DWORD (WINAPI *NativeRumble)(DWORD, XINPUT_VIBRATION *);
typedef DWORD (WINAPI *NativeCapabilities)(DWORD, DWORD, XINPUT_CAPABILITIES *);
typedef void (WINAPI *NativeEnable)(BOOL);
static NativeState native_state;
static NativeRumble native_rumble;
static NativeCapabilities native_caps;
static NativeEnable native_enable;

#ifdef XINPUT_BRIDGE_910
typedef DWORD (WINAPI *NativeAudioGuids)(DWORD, GUID *, GUID *);
static NativeAudioGuids native_audio_guids;
#endif

struct Slot {
    SDL_Gamepad *pad;
    SDL_JoystickID id;
    struct ControllerShortcuts shortcuts;
    DWORD packet;
    XINPUT_GAMEPAD previous;
    struct RumbleState rumble;
#ifdef XINPUT_BRIDGE_ALLSTARS2010
    struct ArcadeTriggers stars_triggers;
    struct ArcadeTriggerConfig stars_config;
    ULONGLONG stars_last_poll;
    bool stars_configured;
#endif
    bool fixed_led;
};
static struct Slot slots[XUSER_MAX_COUNT];
static ULONGLONG discover_at;
static SRWLOCK lock = SRWLOCK_INIT;
static BOOL enabled = TRUE;
static enum { UNINITIALIZED, SDL_INPUT, NATIVE_INPUT } backend;

static bool ConfigureSDL(void)
{
    SDL_SetMainReady();
    GameProfileConfigureInput();
    LoadSharedLedPreset();
    LoadBridgeSettings();
    // Some SDL mappings still read this compatibility hint.
    if (!SDL_SetHintWithPriority("SDL_GAMECONTROLLER_USE_BUTTON_LABELS", "0", SDL_HINT_OVERRIDE))
        return false;
    SDL_SetHintWithPriority(SDL_HINT_JOYSTICK_HIDAPI_WII, "1", SDL_HINT_DEFAULT);
    SDL_SetHintWithPriority(SDL_HINT_JOYSTICK_HIDAPI_SWITCH2, "1", SDL_HINT_DEFAULT);
    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD))
        return false;
    LoadCommunityGamepadMappings();
#ifdef XINPUT_BRIDGE_PILOT_HAPTICS
    if (BridgeHapticFeedbackEnabled())
        EnablePilotHaptics(BridgeHapticLowPercent());
#endif
    SDL_SetGamepadEventsEnabled(false);
    return true;
}

static void InitBackend(void)
{
    if (backend != UNINITIALIZED)
        return;

    // Load the system provider before SDL initializes its own XInput backend.
    HMODULE system = LoadSystemLibrary(L"XInput1_4.dll");
    backend = NATIVE_INPUT;
    if (!system)
        return;
    native_state = (NativeState)GetProcAddress(system, "XInputGetState");
    native_rumble = (NativeRumble)GetProcAddress(system, "XInputSetState");
    native_caps = (NativeCapabilities)GetProcAddress(system, "XInputGetCapabilities");
    native_enable = (NativeEnable)GetProcAddress(system, "XInputEnable");
#ifdef XINPUT_BRIDGE_910
    HMODULE legacy = LoadSystemLibrary(L"XInput9_1_0.dll");
    if (legacy)
        native_audio_guids = (NativeAudioGuids)GetProcAddress(legacy, "XInputGetDSoundAudioDeviceGuids");
#endif

    if (GameProfileUsesNativeInput())
        return;
    WCHAR mode[16];
    if (GetEnvironmentVariableW(L"SDL_XINPUT_BRIDGE_MODE", mode, ARRAYSIZE(mode)) == 6 &&
        lstrcmpiW(mode, L"native") == 0)
        return;

    if (ConfigureSDL())
        backend = SDL_INPUT;
}

#ifdef XINPUT_BRIDGE_ALLSTARS2010
#include "profiles/allstars2010/output.inc"
#endif

static ULONGLONG RefreshSlots(void)
{
#ifdef XINPUT_BRIDGE_ALLSTARS2010
    if (!stars_initialized)
        InitializeStars();
#endif
    SDL_UpdateGamepads();
    ULONGLONG now = GetTickCount64();
    bool vacant = false;
    for (int i = 0; i < XUSER_MAX_COUNT; ++i) {
        struct Slot *slot = &slots[i];
        if (slot->pad && !SDL_GamepadConnected(slot->pad)) {
            ForgetBridgeControllerLed(i);
#ifdef XINPUT_BRIDGE_ALLSTARS2010
            stars_turbo_slots[i] = (struct TurboTriggerSlot){0};
            ForgetArcadeTriggers(&slot->stars_triggers);
            if (stars_haptic_events) {
                UpdateAllStarsHapticEvents(false, 0);
                stars_haptic_sample = 0;
            }
#endif
#ifdef XINPUT_BRIDGE_PILOT_HAPTICS
            ReleasePilotHaptics(i);
#endif
            SDL_CloseGamepad(slot->pad);
            // Only the packet sequence survives a reconnect. Reset the device
            // identity, shortcuts and all feedback before reusing this slot.
            const DWORD packet = slot->packet;
            *slot = (struct Slot){.packet = packet};
            discover_at = 0;
        }
        vacant |= slot->pad == NULL;
        if (slot->pad)
            RefreshBridgeControllerLed(slot->pad);
        bool refresh = slot->rumble.refresh_at && now >= slot->rumble.refresh_at;
#ifdef XINPUT_BRIDGE_PILOT_HAPTICS
        if (slot->pad && UpdatePilotHaptics(i, now))
            refresh = true;
#endif
        if (slot->pad && refresh)
            ApplyGamepadRumble(slot->pad, i, &slot->rumble, enabled != FALSE, now);
    }

    if (!vacant || now < discover_at)
        return now;
    discover_at = now + DISCOVERY_PERIOD_MS;
    int count = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&count);
    for (int i = 0; i < count; ++i) {
        int free_slot = -1;
        int j;
        for (j = 0; j < XUSER_MAX_COUNT; ++j) {
            if (slots[j].id == ids[i])
                break;
            if (!slots[j].pad && free_slot < 0)
                free_slot = j;
        }
        if (j == XUSER_MAX_COUNT && free_slot >= 0) {
            struct Slot *slot = &slots[free_slot];
            slot->pad = SDL_OpenGamepad(ids[i]);
            if (slot->pad) {
                slot->id = ids[i];
                ++slot->packet;
                RegisterBridgeControllerLed(slot->pad, free_slot);
                InitControllerShortcuts(&slot->shortcuts, slot->pad);
                slot->fixed_led = LoadBridgePlayerSettings(slot->pad, free_slot);
#ifdef XINPUT_BRIDGE_PILOT_HAPTICS
                PrimePilotHaptics(slot->pad, free_slot);
#endif
                SetDefaultBridgePlayerLed(slot->pad, free_slot, !slot->fixed_led);
                GameProfileControllerConnected(slot->pad, free_slot, !slot->fixed_led);
                if (slot->fixed_led)
                    ApplyBridgePlayerLedOverride(slot->pad, free_slot);
                else
                    ApplySharedLedPreset(slot->pad, free_slot);
            }
        }
    }
    SDL_free(ids);
    return now;
}

#ifdef XINPUT_BRIDGE_GAME_PROFILES
static DWORD ControllerSlotMask(uint16_t vendor, uint16_t product)
{
    // Leave the caller's input route available if we cannot confirm a slot.
    if (!TryAcquireSRWLockExclusive(&lock))
        return false;
    InitBackend();
    DWORD result = 0;
    if (backend == SDL_INPUT) {
        RefreshSlots();
        for (int i = 0; i < XUSER_MAX_COUNT; ++i) {
            SDL_Gamepad *pad = slots[i].pad;
            if (pad && SDL_GetGamepadVendor(pad) == vendor && SDL_GetGamepadProduct(pad) == product) {
                result |= 1u << i;
            }
        }
    }
    ReleaseSRWLockExclusive(&lock);
    return result;
}

bool BridgeHasController(uint16_t vendor, uint16_t product)
{
    return ControllerSlotMask(vendor, product) != 0;
}

#ifdef XINPUT_BRIDGE_TEAM_SONIC_RACING
DWORD BridgeControllerMask(uint16_t vendor, uint16_t product)
{
    return ControllerSlotMask(vendor, product);
}

static __declspec(thread) SDL_JoystickID direct_read_ids[XUSER_MAX_COUNT];

bool TsrUsesDirectOrder(void)
{
    // A native Xbox can move to native P1 when SDL still owns it at P2.
    // Retain SDL numbering while a member of the original group survives.
    static SDL_JoystickID owners[XUSER_MAX_COUNT];
    AcquireSRWLockExclusive(&lock);
    InitBackend();
    bool direct = false;
    if (backend == SDL_INPUT) {
        RefreshSlots();
        SDL_JoystickID current[XUSER_MAX_COUNT] = {0};
        bool xbox = false, other = false, virtual_pad = false, retained = false;
        for (unsigned i=0; i<XUSER_MAX_COUNT; ++i) {
            SDL_Gamepad *pad = slots[i].pad;
            if (!pad || !SDL_GamepadConnected(pad)) continue;
            if (SDL_GetGamepadSteamHandle(pad)) {
                virtual_pad = true;
                break;
            }
            SDL_GamepadType type = SDL_GetRealGamepadType(pad);
            if (type == SDL_GAMEPAD_TYPE_XBOX360 || type == SDL_GAMEPAD_TYPE_XBOXONE ||
                SDL_GetGamepadVendor(pad) == 0x045e)
                xbox = true;
            else
                other = true;
            current[i] = slots[i].id;
            if (current[i] && current[i] == owners[i])
                retained = true;
        }
        direct = !virtual_pad && ((xbox && other) || retained);
        if (direct)
            memcpy(owners, current, sizeof(owners));
        else
            memset(owners, 0, sizeof(owners));
    }
    ReleaseSRWLockExclusive(&lock);
    return direct;
}

DWORD BridgeReadControllerId(DWORD index)
{
    return index < XUSER_MAX_COUNT ? direct_read_ids[index] : 0;
}

#endif
#endif

static SHORT InvertY(SHORT value)
{
    return value == -32768 ? 32767 : (SHORT)-value;
}

static BYTE ScaleTrigger(SHORT value)
{
    return value <= 0 ? 0 : (BYTE)((value * 255 + 16383) / 32767);
}

static bool ReadMappedButton(SDL_Gamepad *pad, SDL_GamepadButton button)
{
    return button != SDL_GAMEPAD_BUTTON_INVALID && SDL_GetGamepadButton(pad, button);
}

static XINPUT_GAMEPAD ReadGamepad(const struct Slot *slot)
{
    XINPUT_GAMEPAD pad = {0};
    if (!enabled)
        return pad;
    for (int i = 0; i < (int)ARRAYSIZE(button_masks); ++i)
        if (button_masks[i] && (ReadMappedButton(slot->pad, slot->shortcuts.buttons[i]) ||
            ReadMappedButton(slot->pad, slot->shortcuts.extra_buttons[i])))
            pad.wButtons |= button_masks[i];
    pad.sThumbLX = SDL_GetGamepadAxis(slot->pad, SDL_GAMEPAD_AXIS_LEFTX);
    pad.sThumbLY = InvertY(SDL_GetGamepadAxis(slot->pad, SDL_GAMEPAD_AXIS_LEFTY));
    pad.sThumbRX = SDL_GetGamepadAxis(slot->pad, SDL_GAMEPAD_AXIS_RIGHTX);
    pad.sThumbRY = InvertY(SDL_GetGamepadAxis(slot->pad, SDL_GAMEPAD_AXIS_RIGHTY));
    if (slot->shortcuts.triggers[0] != SDL_GAMEPAD_AXIS_INVALID)
        pad.bLeftTrigger = ScaleTrigger(SDL_GetGamepadAxis(slot->pad, slot->shortcuts.triggers[0]));
    if (slot->shortcuts.triggers[1] != SDL_GAMEPAD_AXIS_INVALID)
        pad.bRightTrigger = ScaleTrigger(SDL_GetGamepadAxis(slot->pad, slot->shortcuts.triggers[1]));
    return pad;
}

#ifdef XINPUT_BRIDGE_SONIC4_LAUNCHER
bool ReadBridgeLauncherInput(struct BridgeLauncherInput *input)
{
    *input = (struct BridgeLauncherInput){0};
    AcquireSRWLockExclusive(&lock);
    InitBackend();
    if (backend == SDL_INPUT) {
        RefreshSlots();
        for (unsigned int index = 0; index < XUSER_MAX_COUNT; ++index) {
            SDL_Gamepad *pad = slots[index].pad;
            if (!pad)
                continue;
            input->state = ReadGamepad(&slots[index]);
            input->type = SDL_GetRealGamepadType(pad);
            if (input->type == SDL_GAMEPAD_TYPE_UNKNOWN || input->type == SDL_GAMEPAD_TYPE_STANDARD)
                input->type = SDL_GetGamepadType(pad);
            input->vendor = SDL_GetGamepadVendor(pad);
            ReleaseSRWLockExclusive(&lock);
            return true;
        }
        ReleaseSRWLockExclusive(&lock);
        return false;
    }
    ReleaseSRWLockExclusive(&lock);
    XINPUT_STATE state;
    for (DWORD index = 0; native_state && index < XUSER_MAX_COUNT; ++index) {
        if (native_state(index, &state) == ERROR_SUCCESS) {
            input->state = state.Gamepad;
            return true;
        }
    }
    return false;
}
#endif

static bool GamepadChanged(XINPUT_GAMEPAD a, XINPUT_GAMEPAD b)
{
    return a.wButtons != b.wButtons || a.bLeftTrigger != b.bLeftTrigger ||
           a.bRightTrigger != b.bRightTrigger || a.sThumbLX != b.sThumbLX ||
           a.sThumbLY != b.sThumbLY || a.sThumbRX != b.sThumbRX || a.sThumbRY != b.sThumbRY;
}

#ifdef XINPUT_BRIDGE_PROFILE_READ_ACTION
static SDL_GamepadType ControllerType(SDL_Gamepad *pad)
{
    const SDL_GamepadType type = SDL_GetRealGamepadType(pad);
    return type == SDL_GAMEPAD_TYPE_UNKNOWN || type == SDL_GAMEPAD_TYPE_STANDARD ?
        SDL_GetGamepadType(pad) : type;
}

SDL_GamepadType BridgeControllerType(unsigned int index)
{
    if (index >= XUSER_MAX_COUNT || !TryAcquireSRWLockShared(&lock))
        return SDL_GAMEPAD_TYPE_UNKNOWN;
    SDL_GamepadType type = SDL_GAMEPAD_TYPE_UNKNOWN;
    SDL_Gamepad *pad = backend == SDL_INPUT ? slots[index].pad : NULL;
    if (pad)
        type = ControllerType(pad);
    ReleaseSRWLockShared(&lock);
    return type;
}
#endif

#ifdef XINPUT_BRIDGE_AWAY_OUT
bool BridgeHasOnlyPlayStationControllers(void)
{
    if (!TryAcquireSRWLockShared(&lock))
        return false;

    bool has_playstation = false;
    for (int i = 0; backend == SDL_INPUT && i < XUSER_MAX_COUNT; ++i) {
        SDL_Gamepad *pad = slots[i].pad;
        if (!pad)
            continue;
        const SDL_GamepadType type = ControllerType(pad);
        if (type != SDL_GAMEPAD_TYPE_PS3 && type != SDL_GAMEPAD_TYPE_PS4 && type != SDL_GAMEPAD_TYPE_PS5) {
            has_playstation = false;
            break;
        }
        has_playstation = true;
    }
    ReleaseSRWLockShared(&lock);
    return has_playstation;
}
#endif

static DWORD ReadSdlOrNativeState(DWORD index, XINPUT_STATE *out, bool sdl_only)
{
    if (!out || index >= XUSER_MAX_COUNT)
        return ERROR_BAD_ARGUMENTS;
#ifdef XINPUT_BRIDGE_TEAM_SONIC_RACING
    direct_read_ids[index] = 0;
#endif
    AcquireSRWLockExclusive(&lock);
    InitBackend();
    DWORD result = ERROR_DEVICE_NOT_CONNECTED;
    if (backend == SDL_INPUT) {
        const ULONGLONG now = RefreshSlots();
        struct Slot *slot = &slots[index];
#ifdef XINPUT_BRIDGE_ALLSTARS2010
        UpdateStarsHapticContext(now);
        if (slot->pad)
            UpdateStarsTriggerSlot(slot, now);
#endif
        bool guide_pressed = false;
        bool xbox_guide = false;
        bool screenshot_pressed = false;
        ProfileReadAction profile_action = NULL;
        // Some games poll only player one. A mapped Guide on any slot can open the overlay.
        for (int i = 0; i < XUSER_MAX_COUNT; ++i) {
            struct Slot *guide_slot = &slots[i];
            if (guide_slot->pad && PollOverlayShortcut(&guide_slot->shortcuts, guide_slot->pad, enabled != FALSE)) {
                guide_pressed = true;
                const SDL_GamepadType type = SDL_GetRealGamepadType(guide_slot->pad);
                xbox_guide |= guide_slot->shortcuts.guide_button == SDL_GAMEPAD_BUTTON_GUIDE &&
                    (type == SDL_GAMEPAD_TYPE_XBOX360 || type == SDL_GAMEPAD_TYPE_XBOXONE);
            }
        }
        if (slot->pad) {
            screenshot_pressed = PollScreenshotShortcut(&slot->shortcuts, slot->pad, enabled != FALSE);
            XINPUT_GAMEPAD pad = ReadGamepad(slot);
            if (GamepadChanged(slot->previous, pad)) {
                ++slot->packet;
                slot->previous = pad;
            }
            out->dwPacketNumber = slot->packet;
            out->Gamepad = pad;
#ifdef XINPUT_BRIDGE_TEAM_SONIC_RACING
            if (SDL_GamepadConnected(slot->pad) && !SDL_GetGamepadSteamHandle(slot->pad))
                direct_read_ids[index] = slot->id;
#endif
            result = ERROR_SUCCESS;
            if (enabled && !slot->fixed_led)
                GameProfileUpdateFeedback(slot->pad, index, now);
            profile_action = GameProfileReadAction(slot->pad);
        }
        ReleaseSRWLockExclusive(&lock);
        if (profile_action)
            profile_action();
        if (screenshot_pressed)
            RequestBridgeScreenshot();
        if (guide_pressed)
            RequestBridgeSteamOverlay(xbox_guide);
        return result;
    }
    ReleaseSRWLockExclusive(&lock);
    if (sdl_only)
        return ERROR_DEVICE_NOT_CONNECTED;
    return native_state ? native_state(index, out) : ERROR_DEVICE_NOT_CONNECTED;
}

DWORD WINAPI ReadPad(DWORD index, XINPUT_STATE *out)
{
#ifdef XINPUT_BRIDGE_TEAM_SONIC_RACING
    TsrProviderEntry(State);
#endif
    return ReadSdlOrNativeState(index, out, false);
}

#ifdef XINPUT_BRIDGE_TEAM_SONIC_RACING
DWORD SdlSlotState(DWORD index, XINPUT_STATE *out)
{
    return ReadSdlOrNativeState(index, out, true);
}
#endif

static DWORD ReadSdlOrNativeRumble(DWORD index, XINPUT_VIBRATION *vibration, bool sdl_only)
{
    if (!vibration || index >= XUSER_MAX_COUNT)
        return ERROR_BAD_ARGUMENTS;
    AcquireSRWLockExclusive(&lock);
    InitBackend();
    if (backend == SDL_INPUT) {
        RefreshSlots();
        struct Slot *slot = &slots[index];
        DWORD result = ERROR_DEVICE_NOT_CONNECTED;
        if (slot->pad) {
            SetGamepadRumble(slot->pad, index, &slot->rumble, vibration, enabled != FALSE);
            result = ERROR_SUCCESS;
        }
        ReleaseSRWLockExclusive(&lock);
        return result;
    }
    ReleaseSRWLockExclusive(&lock);
    if (sdl_only)
        return ERROR_DEVICE_NOT_CONNECTED;
    return native_rumble ? native_rumble(index, vibration) : ERROR_DEVICE_NOT_CONNECTED;
}

DWORD WINAPI VibratePad(DWORD index, XINPUT_VIBRATION *vibration)
{
#ifdef XINPUT_BRIDGE_TEAM_SONIC_RACING
    TsrProviderEntry(Rumble);
#endif
    return ReadSdlOrNativeRumble(index, vibration, false);
}

#ifdef XINPUT_BRIDGE_TEAM_SONIC_RACING
DWORD SdlDirectSlotRumble(DWORD index, DWORD expected_id, XINPUT_VIBRATION *vibration)
{
    if (!vibration || index >= XUSER_MAX_COUNT)
        return ERROR_BAD_ARGUMENTS;
    AcquireSRWLockExclusive(&lock);
    struct Slot *slot = &slots[index];
    DWORD result = ERROR_DEVICE_NOT_CONNECTED;
    // Preserve the confirmed input owner without refreshing or redistributing
    // slots between validation and output. Native XInput has its own numbering.
    if (backend == SDL_INPUT && expected_id && slot->id == expected_id &&
        slot->pad && SDL_GamepadConnected(slot->pad) &&
        !SDL_GetGamepadSteamHandle(slot->pad)) {
        SetGamepadRumble(slot->pad, index, &slot->rumble, vibration, enabled != FALSE);
        result = ERROR_SUCCESS;
    }
    ReleaseSRWLockExclusive(&lock);
    return result;
}

DWORD SdlSlotRumble(DWORD index, XINPUT_VIBRATION *vibration)
{
    return ReadSdlOrNativeRumble(index, vibration, true);
}
#endif

static DWORD ReadSdlOrNativeCaps(DWORD index, DWORD flags, XINPUT_CAPABILITIES *out, bool sdl_only)
{
    if (!out || index >= XUSER_MAX_COUNT || (flags & ~XINPUT_FLAG_GAMEPAD))
        return ERROR_BAD_ARGUMENTS;
    AcquireSRWLockExclusive(&lock);
    InitBackend();
    if (backend == SDL_INPUT) {
        RefreshSlots();
        struct Slot *slot = &slots[index];
        DWORD result = ERROR_DEVICE_NOT_CONNECTED;
        if (slot->pad) {
            const bool rumble = CanRumbleGamepad(slot->pad);
            WORD supported_buttons = 0;
            for (int i = 0; i < (int)ARRAYSIZE(button_masks); ++i) {
                const SDL_GamepadButton primary = slot->shortcuts.buttons[i];
                const SDL_GamepadButton extra = slot->shortcuts.extra_buttons[i];
                if (button_masks[i] && primary != SDL_GAMEPAD_BUTTON_INVALID &&
                    (SDL_GamepadHasButton(slot->pad, primary) ||
                     (extra != SDL_GAMEPAD_BUTTON_INVALID && SDL_GamepadHasButton(slot->pad, extra))))
                    supported_buttons |= button_masks[i];
            }

            out->Type = XINPUT_DEVTYPE_GAMEPAD;
            out->SubType = XINPUT_DEVSUBTYPE_GAMEPAD;
            out->Flags = rumble ? XINPUT_CAPS_FFB_SUPPORTED : 0;
            out->Gamepad = (XINPUT_GAMEPAD) {
                supported_buttons,
                slot->shortcuts.triggers[0] != SDL_GAMEPAD_AXIS_INVALID &&
                    SDL_GamepadHasAxis(slot->pad, slot->shortcuts.triggers[0]) ? 255 : 0,
                slot->shortcuts.triggers[1] != SDL_GAMEPAD_AXIS_INVALID &&
                    SDL_GamepadHasAxis(slot->pad, slot->shortcuts.triggers[1]) ? 255 : 0,
                SDL_GamepadHasAxis(slot->pad, SDL_GAMEPAD_AXIS_LEFTX) ? 32767 : 0,
                SDL_GamepadHasAxis(slot->pad, SDL_GAMEPAD_AXIS_LEFTY) ? 32767 : 0,
                SDL_GamepadHasAxis(slot->pad, SDL_GAMEPAD_AXIS_RIGHTX) ? 32767 : 0,
                SDL_GamepadHasAxis(slot->pad, SDL_GAMEPAD_AXIS_RIGHTY) ? 32767 : 0
            };
            out->Vibration = (XINPUT_VIBRATION){ rumble ? 65535 : 0, rumble ? 65535 : 0 };
            result = ERROR_SUCCESS;
        }
        ReleaseSRWLockExclusive(&lock);
        return result;
    }
    ReleaseSRWLockExclusive(&lock);
    if (sdl_only)
        return ERROR_DEVICE_NOT_CONNECTED;
    return native_caps ? native_caps(index, flags, out) : ERROR_DEVICE_NOT_CONNECTED;
}

DWORD WINAPI ReadCapabilities(DWORD index, DWORD flags, XINPUT_CAPABILITIES *out)
{
#ifdef XINPUT_BRIDGE_TEAM_SONIC_RACING
    TsrProviderEntry(Caps);
#endif
    return ReadSdlOrNativeCaps(index, flags, out, false);
}

#ifdef XINPUT_BRIDGE_TEAM_SONIC_RACING
DWORD SdlSlotCaps(DWORD index, DWORD flags, XINPUT_CAPABILITIES *out)
{
    return ReadSdlOrNativeCaps(index, flags, out, true);
}
#endif

void WINAPI EnablePads(BOOL enable)
{
    AcquireSRWLockExclusive(&lock);
    InitBackend();
    if (backend == SDL_INPUT) {
        if ((enabled != FALSE) != (enable != FALSE)) {
            enabled = enable;
#ifdef XINPUT_BRIDGE_ALLSTARS2010
            if (!enabled && stars_haptic_events) {
                UpdateAllStarsHapticEvents(false, 0);
                stars_haptic_sample = 0;
                const ULONGLONG stop_at = GetTickCount64();
                for (unsigned int i = 0; i < XUSER_MAX_COUNT; ++i) {
                    struct Slot *slot = &slots[i];
                    if (slot->pad && SDL_GamepadConnected(slot->pad) &&
                        !UpdateTurboTriggerSlot(slot, stop_at, false, false) && slot->stars_triggers.owned)
                        TickArcadeTriggers(&slot->stars_triggers, slot->stars_triggers.generation,
                            &slot->stars_config, NULL, stop_at, SendMergedTriggerFrame, slot->pad);
                }
            }
#endif
            RefreshSlots();
            ULONGLONG now = GetTickCount64();
            for (int i = 0; i < XUSER_MAX_COUNT; ++i)
                if (slots[i].pad)
                    ApplyGamepadRumble(slots[i].pad, i, &slots[i].rumble, enabled != FALSE, now);
        }
        ReleaseSRWLockExclusive(&lock);
        return;
    }
    ReleaseSRWLockExclusive(&lock);
    if (native_enable)
        native_enable(enable);
}

#ifdef XINPUT_BRIDGE_910
DWORD WINAPI ReadAudioGuids(DWORD index, GUID *render, GUID *capture)
{
    if (index >= XUSER_MAX_COUNT)
        return ERROR_BAD_ARGUMENTS;
    AcquireSRWLockExclusive(&lock);
    InitBackend();
    if (backend == SDL_INPUT) {
        RefreshSlots();
        DWORD result = slots[index].pad ? ERROR_SUCCESS : ERROR_DEVICE_NOT_CONNECTED;
        if (result == ERROR_SUCCESS) {
            // The SDL gamepad bridge does not assign DirectSound endpoints.
            if (render) *render = (GUID){0};
            if (capture) *capture = (GUID){0};
        }
        ReleaseSRWLockExclusive(&lock);
        return result;
    }
    ReleaseSRWLockExclusive(&lock);
    return native_audio_guids ? native_audio_guids(index, render, capture) : ERROR_DEVICE_NOT_CONNECTED;
}
#endif
