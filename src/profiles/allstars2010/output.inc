// Included once by bridge.c. Slot access and timer callbacks share its exclusive lock.
#include "core/feedback/arcade_settings.h"
#include "core/feedback/arcade_sdl.h"
#include "core/feedback/pilot_haptics.h"
#include "race_memory.inc"
#include "trigger_resistance.h"
#include "turbo_trigger_kick.h"

static PTP_TIMER stars_timer;
static const wchar_t *stars_ini;
static bool stars_initialized;
static enum { STARS_PULSE, STARS_RESISTANCE, STARS_RAMP } stars_effect;
static unsigned int stars_trigger_reduction;
static bool stars_haptic_events;
static bool stars_turbo_triggers;
static bool stars_continuous_triggers;
static ULONGLONG stars_haptic_sample;
static bool stars_was_racing;
static struct TurboTriggerSlot {
    SDL_JoystickID id;
    enum ArcadeTriggerDevice device;
    struct TurboKickState kick;
} stars_turbo_slots[XUSER_MAX_COUNT];

bool StartAllStarsHapticEvents(uintptr_t image);
void UpdateAllStarsHapticEvents(bool racing, unsigned int pad_mask);
uint64_t AllStarsTurboTriggerEvent(unsigned int port);

static bool StarsGameFocused(void)
{
    DWORD owner = 0;
    return GetWindowThreadProcessId(GetForegroundWindow(), &owner) && owner == GetCurrentProcessId();
}

static bool SendMergedTriggerFrame(void *context, const struct ArcadeTriggerFrame *frame)
{
    struct ArcadeTriggerFrame tagged = *frame;
    if (stars_effect != STARS_PULSE && tagged.device == ARCADE_DUALSENSE &&
        tagged.effect[39] == 0 && tagged.effect[40] == 0) {
        const bool ramp = stars_effect == STARS_RAMP;
        EncodeStarsResistance(tagged.effect + 21, tagged.motors[0], ramp);
        EncodeStarsResistance(tagged.effect + 10, tagged.motors[1], ramp);
        if (ramp && tagged.active)
            tagged.effect[STARS_MOTOR_POWER_OFFSET] = (uint8_t)(stars_trigger_reduction << 4);
    }
    tagged.effect[39] = 0x53;
    tagged.effect[40] = 0x42;
    return SendArcadeSDLFrame(context, &tagged);
}

static bool UpdateTurboTriggerSlot(struct Slot *slot, ULONGLONG now, bool ready, bool allow_start)
{
    if (!stars_turbo_triggers)
        return false;
    const unsigned int port = (unsigned int)(slot - slots);
    struct TurboTriggerSlot *output = &stars_turbo_slots[port];
    if (!slot->pad || !SDL_GamepadConnected(slot->pad)) {
        *output = (struct TurboTriggerSlot){0};
        return false;
    }
    if (output->id != slot->id) {
        *output = (struct TurboTriggerSlot){.id = slot->id, .device = ArcadeSDLDevice(slot->pad)};
        if (!BridgeRumblePercent(port))
            output->device = ARCADE_NO_TRIGGERS;
        const SDL_GUID guid = SDL_GetJoystickGUID(SDL_GetGamepadJoystick(slot->pad));
        if (output->device == ARCADE_DUALSENSE && guid.data[14] != 'h')
            output->device = ARCADE_NO_TRIGGERS;
    }
    if (output->device == ARCADE_NO_TRIGGERS)
        return false;

    const uint64_t event = ready ? AllStarsTurboTriggerEvent(port) : 0;
    const bool was_owned = output->kick.owned;
    const bool owned = TickTurboKick(&output->kick, output->device, event, (uint32_t)now, allow_start,
        SendMergedTriggerFrame, slot->pad);
    if (was_owned && !owned)
        ForgetArcadeTriggers(&slot->stars_triggers);
    return owned;
}

static void CALLBACK StarsWatchdog(PTP_CALLBACK_INSTANCE instance, void *context, PTP_TIMER timer)
{
    (void)instance;
    (void)context;
    (void)timer;
    if (!TryAcquireSRWLockExclusive(&lock))
        return;
    const ULONGLONG now = GetTickCount64();
    const bool focused = StarsGameFocused();
    const bool racing = StarsRaceActive(now, focused && enabled);
    // The watchdog can observe a pause before the next XInput poll.
    // Clear race cues once, without suppressing subsequent menu navigation.
    if (stars_haptic_sample && (!focused || !enabled || now > stars_haptic_sample + 100 ||
        (stars_was_racing && !racing))) {
        UpdateAllStarsHapticEvents(false, 0);
        stars_haptic_sample = 0;
    }
    for (unsigned int i = 0; i < XUSER_MAX_COUNT; ++i) {
        struct Slot *slot = &slots[i];
        const bool ready = enabled && racing && now - slot->stars_last_poll <= 100;
        if (UpdateTurboTriggerSlot(slot, now, ready, false) ||
            !slot->pad || !slot->stars_triggers.owned || ready)
            continue;
        if (SDL_GamepadConnected(slot->pad))
            TickArcadeTriggers(&slot->stars_triggers, slot->stars_triggers.generation,
                &slot->stars_config, NULL, now, SendMergedTriggerFrame, slot->pad);
    }
    ReleaseSRWLockExclusive(&lock);
}

static void InitializeStars(void)
{
    stars_initialized = true;
    wchar_t executable[MAX_PATH];
    const DWORD length = GetModuleFileNameW(NULL, executable, ARRAYSIZE(executable));
    if (!length || length >= ARRAYSIZE(executable))
        return;
    const wchar_t *name = wcsrchr(executable, L'\\');
    if (!name || lstrcmpiW(name + 1, L"Sonic & SEGA All-Stars Racing.exe") != 0)
        return;

    stars_ini = BridgeSettingsPath();
    if (!stars_ini[0])
        return;
    wchar_t option[16];
    GetPrivateProfileStringW(L"allstars2010", L"HapticPilot", L"off", option, ARRAYSIZE(option), stars_ini);
    if (lstrcmpiW(option, L"on") || !MatchesAllStarsBuild((uintptr_t)GetModuleHandleW(NULL), executable))
        return;
    const unsigned int low_percent = GetPrivateProfileIntW(L"allstars2010", L"HapticLowPercent", 100, stars_ini);
    GetPrivateProfileStringW(L"allstars2010", L"HapticEvents", L"off", option, ARRAYSIZE(option), stars_ini);
    if (lstrcmpiW(option, L"on") != 0) {
        EnablePilotHaptics(low_percent);
        return;
    }
    HMODULE module;
    GetPrivateProfileStringW(L"allstars2010", L"TurboTriggerKick", L"off", option, ARRAYSIZE(option), stars_ini);
    stars_turbo_triggers = lstrcmpiW(option, L"on") == 0;
    GetPrivateProfileStringW(L"allstars2010", L"TriggerFeedback", L"off", option, ARRAYSIZE(option), stars_ini);
    stars_continuous_triggers = lstrcmpiW(option, L"on") == 0;
    wchar_t effect[16];
    GetPrivateProfileStringW(L"allstars2010", L"TriggerEffect", L"pulse", effect, ARRAYSIZE(effect), stars_ini);
    if (lstrcmpiW(effect, L"resistance") == 0) {
        stars_effect = STARS_RESISTANCE;
    } else if (lstrcmpiW(effect, L"ramp") == 0) {
        stars_effect = STARS_RAMP;
        stars_trigger_reduction = GetPrivateProfileIntW(L"allstars2010", L"TriggerPowerReduction",
            STARS_TRIGGER_REDUCTION, stars_ini);
        if (stars_trigger_reduction > STARS_TRIGGER_REDUCTION)
            stars_trigger_reduction = STARS_TRIGGER_REDUCTION;
    }
    stars_timer = CreateThreadpoolTimer(StarsWatchdog, NULL, NULL);
    if (!stars_timer)
        return;
    // Hooks, timer and controller workers share the lifetime of this process.
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
            (const wchar_t *)&stars_initialized, &module)) {
        CloseThreadpoolTimer(stars_timer);
        stars_timer = NULL;
        return;
    }
    stars_haptic_events = StartAllStarsHapticEvents(race_image);
    if (!stars_haptic_events) {
        CloseThreadpoolTimer(stars_timer);
        stars_timer = NULL;
        return;
    }
    EnablePilotHaptics(low_percent);
    const DWORD period = stars_turbo_triggers ? 20 : 40;
    LARGE_INTEGER due;
    due.QuadPart = -(LONGLONG)period * 10000;
    FILETIME deadline = {due.LowPart, (DWORD)due.HighPart};
    SetThreadpoolTimer(stars_timer, &deadline, period, 0);
}

static void UpdateStarsHapticContext(ULONGLONG now)
{
    if (!stars_haptic_events || now < stars_haptic_sample)
        return;
    stars_haptic_sample = now + 16;
    const bool focused = StarsGameFocused();
    const bool racing = StarsRaceActive(now, focused && enabled);
    unsigned int pads = 0;
    for (unsigned int i = 0; i < XUSER_MAX_COUNT; ++i) {
        if (enabled && focused && slots[i].pad && SDL_GamepadConnected(slots[i].pad))
            pads |= 1u << i;
    }
    stars_was_racing = racing;
    UpdateAllStarsHapticEvents(racing, pads);
}

static void UpdateStarsTriggerSlot(struct Slot *slot, ULONGLONG now)
{
    if (!stars_timer || !BridgeRumblePercent((unsigned int)(slot - slots)))
        return;
    if (!slot->stars_configured) {
        slot->stars_configured = true;
        // The compiled SDL 3.4.16 HIDAPI driver consumes the merged trigger tag.
        const SDL_GUID guid = SDL_GetJoystickGUID(SDL_GetGamepadJoystick(slot->pad));
        if (stars_continuous_triggers && guid.data[14] == 'h' && ArcadeSDLDevice(slot->pad) == ARCADE_DUALSENSE) {
            slot->stars_config = ReadArcadeTriggerConfig(stars_ini, L"allstars2010", L"ps5",
                SDL_GetGamepadVendor(slot->pad), SDL_GetGamepadProduct(slot->pad), true);
        }
    }
    slot->stars_last_poll = now;
    const bool focused = StarsGameFocused();
    const bool racing = StarsRaceActive(now, focused && enabled);
    if (UpdateTurboTriggerSlot(slot, now, enabled && focused && racing, true) || !slot->stars_config.enabled)
        return;
    struct ArcadeTriggerSample sample = {
        .racing = racing, .focused = focused, .enabled = enabled != FALSE, .observed_at = now
    };
    if (!ReadArcadeSDLInputs(slot->pad, slot->shortcuts.triggers, &sample))
        sample.enabled = false;
    if (stars_effect != STARS_PULSE) {
        // The controller's position map supplies the ramp across the pull.
        // Feed the configured ceiling for each available, mapped trigger.
        sample.axes[0] = sample.axes[1] = UINT16_MAX;
    }
    if (!slot->stars_triggers.connected) {
        struct ArcadeTriggerFrame frame;
        if (!BuildArcadeTriggerFrame(ARCADE_DUALSENSE, &slot->stars_config, &sample, now, &frame) || !frame.active)
            return;
        ConnectArcadeTriggers(&slot->stars_triggers, ARCADE_DUALSENSE);
    }
    TickArcadeTriggers(&slot->stars_triggers, slot->stars_triggers.generation, &slot->stars_config,
        &sample, now, SendMergedTriggerFrame, slot->pad);
}
