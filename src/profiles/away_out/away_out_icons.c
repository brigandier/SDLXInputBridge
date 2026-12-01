#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <MinHook.h>
#include <intrin.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include "away_out_icons.h"
#include "away_out_layout.h"
#include "core/controller_slots.h"

enum {
    AWAY_OUT_IMAGE_SIZE = 0x4841000,
    AWAY_OUT_TIMESTAMP = 0x65805b5a,
    AWAY_OUT_READ_DEVICE_RVA = 0x53a620,
    AWAY_OUT_WIDGET_CALL_RVA = 0x4a2a18,
    AWAY_OUT_WIDGET_RETURN_RVA = AWAY_OUT_WIDGET_CALL_RVA + 5,
    AWAY_OUT_APPEND_ICON_RVA = 0x4a0ee0,
    AWAY_OUT_WIDGET_OVERRIDE_RETURN_RVA = 0x4a29bb,
    AWAY_OUT_WIDGET_PLAYER_RETURN_RVA = 0x4a2a29,
    AWAY_OUT_WIDGET_FALLBACK_RETURN_RVA = 0x4a2a43,
    AWAY_OUT_DUALSHOCK_CASE_RVA = 0x4a0f14,
    AWAY_OUT_XBOX_ONE_NAME_RVA = 0x4182e58,
    AWAY_OUT_XBOX_360_NAME_RVA = 0x4182e60,
    AWAY_OUT_DUALSHOCK_NAME_RVA = 0x4182e68
};

struct HazeInputDevice {
    uint32_t connection_flags;
    int32_t controller_id;
    uint64_t controller_type;
};

_Static_assert(sizeof(struct HazeInputDevice) == 16, "Unexpected HazeInputDevice layout");
_Static_assert(AWAY_OUT_WIDGET_CALL_RVA % 8 == 0, "The widget call must be aligned");

typedef const struct HazeInputDevice *(*ReadInputDevice)(const void *player);
typedef void (*AppendIcon)(void *widget, uint64_t controller_type);

static INIT_ONCE install_once = INIT_ONCE_STATIC_INIT;
static volatile LONG install_attempted;
static const BYTE *game_image;
static AppendIcon original_append_icon;
static __declspec(thread) struct HazeInputDevice display_device;

static bool IsPlayStation(SDL_GamepadType type)
{
    return type == SDL_GAMEPAD_TYPE_PS3 || type == SDL_GAMEPAD_TYPE_PS4 || type == SDL_GAMEPAD_TYPE_PS5;
}

uint64_t AwayOutDisplayFamily(int32_t controller_id, uint64_t family, bool allow_family_fallback)
{
    const uint64_t xbox_one = *(const uint64_t *)(game_image + AWAY_OUT_XBOX_ONE_NAME_RVA);
    const uint64_t xbox_360 = *(const uint64_t *)(game_image + AWAY_OUT_XBOX_360_NAME_RVA);
    const uint64_t dualshock = *(const uint64_t *)(game_image + AWAY_OUT_DUALSHOCK_NAME_RVA);
    if (!dualshock || (family != xbox_one && family != xbox_360))
        return family;

    // On Windows the game reserves device ID zero for the keyboard and numbers pads from one.
    if (controller_id >= 1 && controller_id <= 4 &&
        IsPlayStation(BridgeControllerType((unsigned int)(controller_id - 1))))
        return dualshock;
    return allow_family_fallback && BridgeHasOnlyPlayStationControllers() ? dualshock : family;
}

uint64_t AwayOutSharedMenuFamily(uint64_t family)
{
    const uint64_t xbox = *(const uint64_t *)(game_image + AWAY_OUT_XBOX_ONE_NAME_RVA);
    const uint64_t xbox_360 = *(const uint64_t *)(game_image + AWAY_OUT_XBOX_360_NAME_RVA);
    const uint64_t dualshock = *(const uint64_t *)(game_image + AWAY_OUT_DUALSHOCK_NAME_RVA);
    if (!dualshock || (family != xbox && family != xbox_360 && family != dualshock))
        return family;

    const SDL_GamepadType type = BridgeControllerType(0);
    if (IsPlayStation(type))
        return dualshock;
    if (family == dualshock && (type == SDL_GAMEPAD_TYPE_XBOX360 || type == SDL_GAMEPAD_TYPE_XBOXONE))
        return xbox;
    return type == SDL_GAMEPAD_TYPE_UNKNOWN ? AwayOutDisplayFamily(-1, family, true) : family;
}

static const struct HazeInputDevice *ReadIconDevice(const void *player)
{
    const ReadInputDevice read = (ReadInputDevice)(const void *)(game_image + AWAY_OUT_READ_DEVICE_RVA);
    const struct HazeInputDevice *device = read(player);
    if (!device)
        return device;

    const uint64_t family = AwayOutDisplayFamily(device->controller_id, device->controller_type, false);
    if (family == device->controller_type)
        return device;

    display_device = *device;
    display_device.controller_type = family;
    return &display_device;
}

static void AppendDisplayIcon(void *widget, uint64_t controller_type)
{
    const void *caller = _ReturnAddress();
    if (caller == game_image + AWAY_OUT_WIDGET_OVERRIDE_RETURN_RVA ||
        caller == game_image + AWAY_OUT_WIDGET_PLAYER_RETURN_RVA ||
        caller == game_image + AWAY_OUT_WIDGET_FALLBACK_RETURN_RVA)
        controller_type = AwayOutMenuIconFamily(widget, controller_type);
    original_append_icon(widget, controller_type);
}

static const BYTE *LocateVerifiedGame(void)
{
    const HMODULE module = GetModuleHandleW(NULL);
    wchar_t path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(module, path, ARRAYSIZE(path));
    if (!length || length >= ARRAYSIZE(path))
        return NULL;
    const wchar_t *name = wcsrchr(path, L'\\');
    if (_wcsicmp(name ? name + 1 : path, L"AWayOut.exe"))
        return NULL;

    const BYTE *image = (const BYTE *)module;
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)image;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 0 || dos->e_lfanew > 4096)
        return NULL;
    const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)(image + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 ||
        nt->FileHeader.TimeDateStamp != AWAY_OUT_TIMESTAMP ||
        nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
        nt->OptionalHeader.SizeOfImage != AWAY_OUT_IMAGE_SIZE)
        return NULL;

    static const BYTE read_device[] = {0x48, 0x8d, 0x81, 0x70, 0x03, 0, 0, 0xc3};
    static const BYTE widget_call[] = {0xe8, 0x03, 0x7c, 0x09, 0, 0x48, 0x8b, 0xcf,
                                       0x48, 0x8b, 0x50, 0x08, 0xe8, 0xb7, 0xe4, 0xff, 0xff};
    static const BYTE append_icon[] = {0x48, 0x89, 0x54, 0x24, 0x10, 0x55, 0x56, 0x48, 0x8d};
    static const BYTE override_call[] = {0xe8, 0x25, 0xe5, 0xff, 0xff};
    static const BYTE fallback_call[] = {0xe8, 0x9d, 0xe4, 0xff, 0xff};
    static const BYTE dualshock_case[] = {0x48, 0x3b, 0x15, 0x4d, 0x1f, 0xce, 0x03};
    if (memcmp(image + AWAY_OUT_READ_DEVICE_RVA, read_device, sizeof(read_device)) ||
        memcmp(image + AWAY_OUT_WIDGET_CALL_RVA, widget_call, sizeof(widget_call)) ||
        memcmp(image + AWAY_OUT_APPEND_ICON_RVA, append_icon, sizeof(append_icon)) ||
        memcmp(image + AWAY_OUT_WIDGET_OVERRIDE_RETURN_RVA - sizeof(override_call), override_call, sizeof(override_call)) ||
        memcmp(image + AWAY_OUT_WIDGET_FALLBACK_RETURN_RVA - sizeof(fallback_call), fallback_call, sizeof(fallback_call)) ||
        memcmp(image + AWAY_OUT_DUALSHOCK_CASE_RVA, dualshock_case, sizeof(dualshock_case)))
        return NULL;
    return image;
}

typedef PVOID (WINAPI *AllocateWithRequirements)(HANDLE, PVOID, SIZE_T, ULONG, ULONG,
                                                 MEM_EXTENDED_PARAMETER *, ULONG);

static bool RedirectWidgetCall(void)
{
    const HMODULE kernel = GetModuleHandleW(L"KernelBase.dll");
    if (!kernel)
        return false;
    const AllocateWithRequirements allocate =
        (AllocateWithRequirements)GetProcAddress(kernel, "VirtualAlloc2");
    if (!allocate)
        return false;

    // Keep the new destination within reach of the existing x64 relative call.
    const uintptr_t call = (uintptr_t)(game_image + AWAY_OUT_WIDGET_CALL_RVA);
    const uintptr_t reach = 0x40000000;
    SYSTEM_INFO system;
    GetSystemInfo(&system);
    const uintptr_t mask = system.dwAllocationGranularity - 1;
    const uintptr_t minimum = (uintptr_t)system.lpMinimumApplicationAddress;
    const uintptr_t maximum = (uintptr_t)system.lpMaximumApplicationAddress;
    const uintptr_t low = call > reach + minimum ? call - reach : minimum;
    const uintptr_t high = call < maximum - reach ? call + reach : maximum;
    MEM_ADDRESS_REQUIREMENTS range = {
        (PVOID)((low + mask) & ~mask), (PVOID)((high & ~mask) - 1), 0
    };
    MEM_EXTENDED_PARAMETER parameter = {0};
    parameter.Type = MemExtendedParameterAddressRequirements;
    parameter.Pointer = &range;
    BYTE *relay = allocate(NULL, NULL, system.dwPageSize, MEM_RESERVE | MEM_COMMIT,
                           PAGE_READWRITE, &parameter, 1);
    if (!relay)
        return false;

    static const BYTE jump[] = {0xff, 0x25, 0, 0, 0, 0};
    const uintptr_t destination = (uintptr_t)ReadIconDevice;
    memcpy(relay, jump, sizeof(jump));
    memcpy(relay + sizeof(jump), &destination, sizeof(destination));
    DWORD old;
    if (!VirtualProtect(relay, system.dwPageSize, PAGE_EXECUTE_READ, &old) ||
        !FlushInstructionCache(GetCurrentProcess(), relay, sizeof(jump) + sizeof(destination))) {
        VirtualFree(relay, 0, MEM_RELEASE);
        return false;
    }

    // The call and the following three bytes fit in one aligned, atomic write.
    static const BYTE original_bytes[] = {0xe8, 0x03, 0x7c, 0x09, 0, 0x48, 0x8b, 0xcf};
    BYTE redirected[sizeof(original_bytes)];
    memcpy(redirected, original_bytes, sizeof(redirected));
    const int32_t displacement = (int32_t)((intptr_t)relay - (intptr_t)(game_image + AWAY_OUT_WIDGET_RETURN_RVA));
    memcpy(redirected + 1, &displacement, sizeof(displacement));

    if (!VirtualProtect((PVOID)call, sizeof(redirected), PAGE_EXECUTE_READWRITE, &old)) {
        VirtualFree(relay, 0, MEM_RELEASE);
        return false;
    }
    LONG64 expected, replacement;
    memcpy(&expected, original_bytes, sizeof(expected));
    memcpy(&replacement, redirected, sizeof(replacement));
    const bool installed =
        InterlockedCompareExchange64((volatile LONG64 *)call, replacement, expected) == expected;
    if (installed)
        FlushInstructionCache(GetCurrentProcess(), (const void *)call, sizeof(redirected));
    DWORD ignored;
    VirtualProtect((PVOID)call, sizeof(redirected), old, &ignored);
    if (!installed)
        VirtualFree(relay, 0, MEM_RELEASE);
    return installed;
}

static BOOL CALLBACK InstallIcons(PINIT_ONCE once, PVOID parameter, PVOID *context)
{
    (void)once;
    (void)parameter;
    (void)context;

    game_image = LocateVerifiedGame();
    if (!game_image)
        return TRUE;

    HMODULE self;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            (LPCWSTR)(const void *)ReadIconDevice, &self))
        return TRUE;

    RedirectWidgetCall();
    AwayOutInstallLayout(game_image);
    if (MH_Initialize() == MH_OK) {
        LPVOID target = (LPVOID)(game_image + AWAY_OUT_APPEND_ICON_RVA);
        if (MH_CreateHook(target, (LPVOID)AppendDisplayIcon, (LPVOID *)&original_append_icon) != MH_OK ||
            MH_EnableHook(target) != MH_OK)
            MH_Uninitialize();
        else
            AwayOutInstallLobbyImage();
    }
    return TRUE;
}

bool AwayOutShouldEnableIcons(void)
{
    return !InterlockedCompareExchange(&install_attempted, 0, 0);
}

void EnableAwayOutIcons(void)
{
    InitOnceExecuteOnce(&install_once, InstallIcons, NULL, NULL);
    InterlockedExchange(&install_attempted, 1);
}
