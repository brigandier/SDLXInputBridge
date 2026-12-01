#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <MinHook.h>
#include <string.h>
#include "persona5_autofind.h"
#include "persona5_feedback.h"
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
    PERSONA_DS4_PROFILE = 1,
    PERSONA_DUALSENSE_PROFILE = 2,
    PERSONA_SWITCH_PROFILE = 3,
    PERSONA_XBOX_PROFILE = 4
};

typedef int (*ReadPersonaProfile)(unsigned int index);
static ReadPersonaProfile original_profile;
static INIT_ONCE install_once = INIT_ONCE_STATIC_INIT;
static volatile LONG install_attempted;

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
    return Persona5FeedbackActive() && pad &&
        !InterlockedCompareExchange(&install_attempted, 0, 0) &&
        Persona5LocalAutoFindProfile(SDL_GetRealGamepadType(pad)) != 0;
}

static int ReadAutoFindProfile(unsigned int index)
{
    const int original = original_profile(index);
    if (original)
        return original;
    return Persona5LocalAutoFindProfile(BridgeControllerType(index));
}

static LPVOID LocateAutoFindRoutine(void)
{
    const BYTE *image = (const BYTE *)GetModuleHandleW(NULL);
    if (!image)
        return NULL;

    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)image;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE)
        return NULL;
    const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)(image + dos->e_lfanew);
    static const DWORD steam_cases[] = {
        PERSONA_DEFAULT_CASE_RVA, PERSONA_XBOX_CASE_RVA, PERSONA_XBOX_CASE_RVA, PERSONA_XBOX_CASE_RVA,
        PERSONA_XBOX_CASE_RVA, PERSONA_DS4_CASE_RVA, PERSONA_XBOX_CASE_RVA, PERSONA_XBOX_CASE_RVA,
        PERSONA_SWITCH_CASE_RVA, PERSONA_XBOX_CASE_RVA, PERSONA_SWITCH_CASE_RVA, PERSONA_XBOX_CASE_RVA,
        PERSONA_XBOX_CASE_RVA, PERSONA_DUALSENSE_CASE_RVA
    };
    if (nt->Signature != IMAGE_NT_SIGNATURE ||
        nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
        nt->OptionalHeader.SizeOfImage < PERSONA_PROFILE_TABLE_RVA + sizeof(steam_cases))
        return NULL;

    // The verified build looks up the Steam XInput slot, then selects one of four icon families.
    static const BYTE entry[] = {0x48, 0x89, 0x5c, 0x24, 0x08, 0x57, 0x48, 0x83, 0xec, 0x20, 0x8b, 0xf9};
    static const BYTE slot_call[] = {0xff, 0x90, 0x30, 0x01, 0x00, 0x00};
    static const BYTE type_call[] = {0x41, 0xff, 0x90, 0x28, 0x01, 0x00, 0x00};
    if (memcmp(image + PERSONA_AUTOFIND_RVA, entry, sizeof(entry)) ||
        memcmp(image + PERSONA_STEAM_SLOT_CALL_RVA, slot_call, sizeof(slot_call)) ||
        memcmp(image + PERSONA_STEAM_TYPE_CALL_RVA, type_call, sizeof(type_call)) ||
        memcmp(image + PERSONA_PROFILE_TABLE_RVA, steam_cases, sizeof(steam_cases)))
        return NULL;

    static const DWORD profile_cases[] = {
        PERSONA_DS4_CASE_RVA, PERSONA_DUALSENSE_CASE_RVA, PERSONA_SWITCH_CASE_RVA, PERSONA_XBOX_CASE_RVA
    };
    for (unsigned i = 0; i < ARRAYSIZE(profile_cases); ++i) {
        const BYTE profile_case[] = {0xb8, (BYTE)(i + 1), 0, 0, 0, 0x48, 0x8b, 0x5c, 0x24, 0x30};
        if (memcmp(image + profile_cases[i], profile_case, sizeof(profile_case)))
            return NULL;
    }
    return (LPVOID)(image + PERSONA_AUTOFIND_RVA);
}

static BOOL CALLBACK InstallAutoFind(PINIT_ONCE once, PVOID parameter, PVOID *context)
{
    (void)once;
    (void)parameter;
    (void)context;

    LPVOID target = LocateAutoFindRoutine();
    if (!target)
        return TRUE;

    // Keep the callback resident for as long as the game owns the hook.
    HMODULE self;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            (LPCWSTR)(const void *)ReadAutoFindProfile, &self))
        return TRUE;

    const MH_STATUS initialized = MH_Initialize();
    if (initialized != MH_OK && initialized != MH_ERROR_ALREADY_INITIALIZED)
        return TRUE;

    if (MH_CreateHook(target, (LPVOID)ReadAutoFindProfile, (LPVOID *)&original_profile) == MH_OK &&
        MH_EnableHook(target) != MH_OK)
        MH_RemoveHook(target);
    return TRUE;
}

void EnablePersona5AutoFind(void)
{
    InitOnceExecuteOnce(&install_once, InstallAutoFind, NULL, NULL);
    InterlockedExchange(&install_attempted, 1);
}
