#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <MinHook.h>
#include <string.h>
#include "persona5_autofind.h"
#include "persona5_feedback.h"
#include "persona5_runtime.h"
#include "core/controller_slots.h"

enum {
    PERSONA_AUTOFIND_RVA = 0x3164f0,
    PERSONA_STEAM_SLOT_CALL_RVA = 0x316526,
    PERSONA_STEAM_TYPE_CALL_RVA = 0x31653a,
    PERSONA_DS4_CASE_RVA = 0x31655b,
    PERSONA_DUALSENSE_CASE_RVA = 0x31656b,
    PERSONA_SWITCH_CASE_RVA = 0x31657b,
    PERSONA_XBOX_CASE_RVA = 0x31658b,
    PERSONA_DEFAULT_CASE_RVA = 0x31659b,
    PERSONA_PROFILE_TABLE_RVA = 0x3165a8,
    PERSONA_ACTIVE_SLOT_RVA = 0x1ecbb0,
    PERSONA_REFRESH_ICONS_RVA = 0x13c4e90,
    PERSONA_OPTIONS_ICON_CALL_RVA = 0xc3dced,
    PERSONA_CACHE_ICON_CALL_RVA = 0x13c4f03,
    PERSONA_APPLY_ICONS_RVA = 0x13c6440,
    PERSONA_AUTO_ICON_OFFSET = 0x18,
    PERSONA_CACHED_ICON_OFFSET = 0x20,
    PERSONA_KEYBOARD_ICONS = 4,
    PERSONA_DS4_PROFILE = 1,
    PERSONA_DUALSENSE_PROFILE = 2,
    PERSONA_SWITCH_PROFILE = 3,
    PERSONA_XBOX_PROFILE = 4,
    PERSONA_AUTOFIND_RETRY_MS = 250
};

typedef int (*ReadPersonaProfile)(unsigned int index);
typedef unsigned int (*ReadPersonaActiveSlot)(void);
typedef void (*SetPersonaIcons)(void *display);
static ReadPersonaProfile original_profile;
static ReadPersonaActiveSlot read_active_slot;
static SetPersonaIcons original_refresh_icons;
static SetPersonaIcons apply_icons;
static INIT_ONCE install_once = INIT_ONCE_STATIC_INIT;
static volatile LONG install_finished;
static volatile LONG64 next_install_attempt;
static bool profile_hook_installed;

static int Persona5LocalAutoFindProfile(SDL_GamepadType type)
{
    switch (type) {
    case SDL_GAMEPAD_TYPE_PS3:
    case SDL_GAMEPAD_TYPE_PS4:
        return PERSONA_DS4_PROFILE;
    case SDL_GAMEPAD_TYPE_PS5:
        return PERSONA_DUALSENSE_PROFILE;
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
        return PERSONA_SWITCH_PROFILE;
    case SDL_GAMEPAD_TYPE_XBOX360:
    case SDL_GAMEPAD_TYPE_XBOXONE:
        return PERSONA_XBOX_PROFILE;
    default:
        return 0;
    }
}

bool Persona5ShouldEnableAutoFind(SDL_Gamepad *pad)
{
    if (!pad)
        return false;
    const SDL_GamepadType type = SDL_GetRealGamepadType(pad);
    return Persona5FeedbackActive() &&
        !InterlockedCompareExchange(&install_finished, 0, 0) &&
        GetTickCount64() >= (ULONGLONG)InterlockedCompareExchange64(&next_install_attempt, 0, 0) &&
        (Persona5LocalAutoFindProfile(type) || Persona5LocalAutoFindProfile(SDL_GetGamepadType(pad)));
}

static int SelectAutoFindProfile(int steam, int local)
{
    // SDL can identify a physical pad while Steam reports its virtual Xbox representation.
    if (local && (local != PERSONA_XBOX_PROFILE || !steam))
        return local;
    return steam;
}

static int ReadAutoFindProfile(unsigned int index)
{
    return SelectAutoFindProfile(original_profile(index),
        Persona5LocalAutoFindProfile(BridgeControllerType(index)));
}

static void RefreshAutoFindIcons(void *display)
{
    original_refresh_icons(display);

    // The title can cache Xbox before the native refresh allows an automatic update.
    const uintptr_t object = (uintptr_t)display;
    BYTE automatic;
    unsigned int cached;
    if (!Persona5Read(object, PERSONA_AUTO_ICON_OFFSET, &automatic, sizeof(automatic)) || automatic != 1 ||
        !Persona5Read(object, PERSONA_CACHED_ICON_OFFSET, &cached, sizeof(cached)) || cached >= PERSONA_KEYBOARD_ICONS)
        return;

    const unsigned int index = read_active_slot();
    const int local = Persona5LocalAutoFindProfile(BridgeControllerType(index));
    if (!local)
        return;
    const unsigned int icon = (unsigned int)(SelectAutoFindProfile(original_profile(index), local) - 1);
    if (icon >= PERSONA_KEYBOARD_ICONS || icon == cached)
        return;
    *(unsigned int *)(object + PERSONA_CACHED_ICON_OFFSET) = icon;
    apply_icons(display);
}

static bool MatchesAutoFindRoutine(const BYTE *image)
{
    static const DWORD steam_cases[] = {
        PERSONA_DEFAULT_CASE_RVA, PERSONA_XBOX_CASE_RVA, PERSONA_XBOX_CASE_RVA, PERSONA_XBOX_CASE_RVA,
        PERSONA_XBOX_CASE_RVA, PERSONA_DS4_CASE_RVA, PERSONA_XBOX_CASE_RVA, PERSONA_XBOX_CASE_RVA,
        PERSONA_SWITCH_CASE_RVA, PERSONA_XBOX_CASE_RVA, PERSONA_SWITCH_CASE_RVA, PERSONA_XBOX_CASE_RVA,
        PERSONA_XBOX_CASE_RVA, PERSONA_DUALSENSE_CASE_RVA
    };
    // The verified build looks up the Steam XInput slot, then selects one of four icon families.
    static const BYTE entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x57, 0x48, 0x83, 0xec, 0x20, 0x8b, 0xf9};
    static const BYTE slot_call[] = {0xff, 0x90, 0x30, 0x01, 0x00, 0x00};
    static const BYTE type_call[] = {0x41, 0xff, 0x90, 0x28, 0x01, 0x00, 0x00};
    if (memcmp(image + PERSONA_AUTOFIND_RVA, entry, sizeof(entry)) ||
        memcmp(image + PERSONA_STEAM_SLOT_CALL_RVA, slot_call, sizeof(slot_call)) ||
        memcmp(image + PERSONA_STEAM_TYPE_CALL_RVA, type_call, sizeof(type_call)) ||
        memcmp(image + PERSONA_PROFILE_TABLE_RVA, steam_cases, sizeof(steam_cases)))
        return false;

    static const DWORD profile_cases[] = {
        PERSONA_DS4_CASE_RVA, PERSONA_DUALSENSE_CASE_RVA, PERSONA_SWITCH_CASE_RVA, PERSONA_XBOX_CASE_RVA
    };
    for (unsigned i = 0; i < ARRAYSIZE(profile_cases); ++i) {
        const BYTE profile_case[] = {0xb8, (BYTE)(i + 1), 0, 0, 0, 0x48, 0x8b, 0x5c, 0x24, 0x30};
        if (memcmp(image + profile_cases[i], profile_case, sizeof(profile_case)))
            return false;
    }
    return true;
}

static bool MatchesIconRefresh(const BYTE *image)
{
    static const BYTE active_slot[] = {0x48, 0x8b, 0x0d, 0x91, 0xa5, 0x34, 0x02};
    static const BYTE refresh[] = {0x40, 0x53, 0x48, 0x83, 0xec, 0x20, 0x48, 0x8b, 0x05};
    static const BYTE options_call[] = {0xe8, 0xce, 0x85, 0x78, 0x00, 0x44, 0x8b, 0x06};
    static const BYTE apply_call[] = {0x89, 0x43, 0x20, 0x48, 0x83, 0xc4, 0x20, 0x5b,
                                     0xe9, 0x38, 0x15, 0x00, 0x00};
    return !memcmp(image + PERSONA_ACTIVE_SLOT_RVA, active_slot, sizeof(active_slot)) &&
        !memcmp(image + PERSONA_REFRESH_ICONS_RVA, refresh, sizeof(refresh)) &&
        !memcmp(image + PERSONA_OPTIONS_ICON_CALL_RVA, options_call, sizeof(options_call)) &&
        !memcmp(image + PERSONA_CACHE_ICON_CALL_RVA - 8, apply_call, sizeof(apply_call));
}

static MH_STATUS InstallIconHook(LPVOID target, LPVOID callback, LPVOID *original)
{
    MH_STATUS status = MH_CreateHook(target, callback, original);
    if (status == MH_OK) {
        status = MH_EnableHook(target);
        if (status != MH_OK)
            MH_RemoveHook(target);
    }
    return status;
}

static BOOL CALLBACK InstallAutoFind(PINIT_ONCE once, PVOID parameter, PVOID *context)
{
    (void)once;
    (void)parameter;
    (void)context;

    if (GetTickCount64() < (ULONGLONG)InterlockedCompareExchange64(&next_install_attempt, 0, 0))
        return FALSE;
    const BYTE *image = Persona5SteamImage();
    if (!image || (!profile_hook_installed && !MatchesAutoFindRoutine(image))) {
        return TRUE;
    }

    // Keep the callback resident for as long as the game owns the hook.
    HMODULE self;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            (LPCWSTR)(const void *)ReadAutoFindProfile, &self))
        return TRUE;

    const MH_STATUS initialized = MH_Initialize();
    if (initialized != MH_OK && initialized != MH_ERROR_ALREADY_INITIALIZED)
        return TRUE;

    MH_STATUS status = MH_OK;
    if (!profile_hook_installed) {
        status = InstallIconHook((LPVOID)(image + PERSONA_AUTOFIND_RVA), (LPVOID)ReadAutoFindProfile,
                                 (LPVOID *)&original_profile);
        profile_hook_installed = status == MH_OK;
    }
    if (profile_hook_installed && MatchesIconRefresh(image)) {
        read_active_slot = (ReadPersonaActiveSlot)(image + PERSONA_ACTIVE_SLOT_RVA);
        apply_icons = (SetPersonaIcons)(image + PERSONA_APPLY_ICONS_RVA);
        status = InstallIconHook((LPVOID)(image + PERSONA_REFRESH_ICONS_RVA), (LPVOID)RefreshAutoFindIcons,
                                 (LPVOID *)&original_refresh_icons);
    }
    if (status == MH_ERROR_MEMORY_ALLOC) {
        InterlockedExchange64(&next_install_attempt, (LONG64)(GetTickCount64() + PERSONA_AUTOFIND_RETRY_MS));
        return FALSE;
    }
    return TRUE;
}

void EnablePersona5AutoFind(void)
{
    if (InitOnceExecuteOnce(&install_once, InstallAutoFind, NULL, NULL))
        InterlockedExchange(&install_finished, 1);
}
