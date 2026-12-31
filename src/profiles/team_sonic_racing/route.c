#define WIN32_LEAN_AND_MEAN
#include "route.h"
#include <intrin.h>
#include <wchar.h>

typedef DWORD (WINAPI *StateFn)(DWORD,XINPUT_STATE *);
typedef DWORD (WINAPI *CapsFn)(DWORD,DWORD,XINPUT_CAPABILITIES *);
typedef DWORD (WINAPI *RumbleFn)(DWORD,XINPUT_VIBRATION *);
static FARPROC (WINAPI *original_resolver)(HMODULE, LPCSTR);
static PVOID volatile providers[3];
static __declspec(thread) DWORD entries[3];


FARPROC TsrFilterFactory(FARPROC system);

// This build imports DirectInput8Create directly. Only use its own entry
// while it still points to the system factory. Leave other providers alone.
static bool BindGameFactory(BYTE *base, FARPROC volatile *slot, FARPROC expected)
{
    MEMORY_BASIC_INFORMATION info;
    if (!expected || !VirtualQuery((void *)slot, &info, sizeof(info)) || info.AllocationBase != base ||
        info.State != MEM_COMMIT || (info.Protect != PAGE_READONLY && info.Protect != PAGE_READWRITE) ||
        (uintptr_t)(slot + 1) > (uintptr_t)info.BaseAddress + info.RegionSize || *slot != expected)
        return false;
    FARPROC next = TsrFilterFactory(expected);
    if (!next) return false;
    DWORD previous, ignored;
    if (!VirtualProtect((void *)slot, sizeof(*slot), PAGE_READWRITE, &previous)) return false;
    void *prior = InterlockedCompareExchangePointer((void *volatile *)slot, (void *)next, (void *)expected);
    VirtualProtect((void *)slot, sizeof(*slot), previous, &ignored);
    return prior == (void *)expected;
}

static void CheckGameFactory(BYTE *base)
{
    static volatile LONG attached;
    if (InterlockedCompareExchange(&attached, 0, 0)) return;
    wchar_t path[MAX_PATH];
    UINT length = GetSystemDirectoryW(path, ARRAYSIZE(path));
    if (!length || length >= ARRAYSIZE(path) || wcscat_s(path, ARRAYSIZE(path), L"\\dinput8.dll"))
        return;
    HMODULE system = GetModuleHandleW(path);
    FARPROC expected = system ? GetProcAddress(system, "DirectInput8Create") : NULL;
    if (BindGameFactory(base, (FARPROC volatile *)(base + 0x8340e0), expected))
        InterlockedExchange(&attached, 1);
}

// Count public entries on this thread. An upstream provider can report a
// disconnected slot without entering the SDL bridge. Do not replay an
// operation if it already reached us, especially a motor request.
static void TryAttachRoute(void);
void TsrProviderEntry(unsigned op)
{
    ++entries[op];
    // The game may finish resolving controller imports after process attach.
    static LONG checked;
    if (op == State && !InterlockedCompareExchange(&checked, 1, 0)) {
        DWORD saved = GetLastError();
        TryAttachRoute();
        SetLastError(saved);
    }
}

static PVOID volatile legacy_provider;
static volatile LONG sdl_input_ids[XUSER_MAX_COUNT];
static DWORD WINAPI LegacyRumble(DWORD slot, XINPUT_VIBRATION *motors)
{
    const DWORD id = slot < XUSER_MAX_COUNT ?
        (DWORD)InterlockedCompareExchange(&sdl_input_ids[slot], 0, 0) : 0;
    if (motors && id)
        return SdlDirectSlotRumble(slot, id, motors);
    if (motors && slot < XUSER_MAX_COUNT && TsrUsesDirectOrder())
        return SdlSlotRumble(slot,motors);
    RumbleFn provider = (RumbleFn)InterlockedCompareExchangePointer(&legacy_provider,NULL,NULL);
    DWORD before = entries[Rumble];
    DWORD result = provider(slot,motors);
    if (entries[Rumble] == before && result == ERROR_DEVICE_NOT_CONNECTED && motors && slot < XUSER_MAX_COUNT)
        return SdlSlotRumble(slot,motors);
    return result;
}

// The game resolves vibration separately from the 1.3 controller queries.
static FARPROC LegacyOutput(HMODULE module, LPCSTR symbol, FARPROC original, const void *caller)
{
    if (!module || !original || (uintptr_t)symbol <= 0xffff || lstrcmpA(symbol,"XInputSetState") ||
        GetModuleHandleW(L"xinput9_1_0.dll") != module)
        return original;
    HMODULE source = NULL;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)caller,&source) ||
        source != GetModuleHandleW(NULL) || original == (FARPROC)LegacyRumble)
        return original;
    void *prior = InterlockedCompareExchangePointer(&legacy_provider,(void*)original,NULL);
    return !prior || prior == (void*)original ? (FARPROC)LegacyRumble : original;
}

static DWORD WINAPI GameState(DWORD slot, XINPUT_STATE *state)
{
    DWORD before = entries[State];
    DWORD first = ((StateFn)providers[State])(slot,state);
    DWORD calls = entries[State] - before;
    DWORD result = first;
    bool via_sdl = false;
    if (!calls && state && slot < XUSER_MAX_COUNT) {
        if (first == ERROR_DEVICE_NOT_CONNECTED || (first == ERROR_SUCCESS && TsrUsesDirectOrder())) {
            result = SdlSlotState(slot,state);
            via_sdl = result == ERROR_SUCCESS;
        }
    }
    if (state && slot < XUSER_MAX_COUNT) {
        const DWORD id = result == ERROR_SUCCESS && (calls || via_sdl) ?
            BridgeReadControllerId(slot) : 0;
        InterlockedExchange(&sdl_input_ids[slot], (LONG)id);
    }
    return result;
}

static DWORD WINAPI GameCaps(DWORD slot, DWORD flags, XINPUT_CAPABILITIES *caps)
{
    if (caps && slot < XUSER_MAX_COUNT && !(flags & ~XINPUT_FLAG_GAMEPAD) && TsrUsesDirectOrder()) {
        return SdlSlotCaps(slot,flags,caps);
    }
    DWORD before = entries[Caps];
    DWORD first = ((CapsFn)providers[Caps])(slot,flags,caps);
    DWORD calls = entries[Caps] - before;
    DWORD result = first;
    if (!calls && first == ERROR_DEVICE_NOT_CONNECTED && caps && slot < XUSER_MAX_COUNT && !(flags & ~XINPUT_FLAG_GAMEPAD))
        result = SdlSlotCaps(slot,flags,caps);
    return result;
}

static DWORD WINAPI GameRumble(DWORD slot, XINPUT_VIBRATION *motors)
{
    if (motors && slot < XUSER_MAX_COUNT) {
        DWORD owner = (DWORD)InterlockedCompareExchange(&sdl_input_ids[slot],0,0);
        // A disconnect can end mixed mode before the next input poll.
        if (owner)
            return SdlDirectSlotRumble(slot,owner,motors);
        if (TsrUsesDirectOrder())
            return SdlSlotRumble(slot,motors);
    }
    DWORD before = entries[Rumble];
    DWORD first = ((RumbleFn)providers[Rumble])(slot,motors);
    DWORD calls = entries[Rumble] - before;
    DWORD result = first;
    if (!calls && first == ERROR_DEVICE_NOT_CONNECTED && motors && slot < XUSER_MAX_COUNT)
        result = SdlSlotRumble(slot,motors);
    return result;
}

extern IMAGE_DOS_HEADER __ImageBase;
static FARPROC SelectRoute(HMODULE module, LPCSTR symbol, FARPROC original)
{
    if (!original || !symbol || module != (HMODULE)&__ImageBase) return original;
    const uintptr_t number = (uintptr_t)symbol;
    enum Operation op;
    FARPROC route;
    if (number == 2 || (number > 0xffff && !lstrcmpA(symbol,"XInputGetState"))) {
        op = State;
        route = (FARPROC)GameState;
    } else if (number == 4 || (number > 0xffff && !lstrcmpA(symbol,"XInputGetCapabilities"))) {
        op = Caps;
        route = (FARPROC)GameCaps;
    } else if (number == 3 || (number > 0xffff && !lstrcmpA(symbol,"XInputSetState"))) {
        op = Rumble;
        route = (FARPROC)GameRumble;
    } else return original;
    void *old = InterlockedCompareExchangePointer(&providers[op], (void*)original, NULL);
    if (old && old != (void*)original) return original;
    return route;
}

static FARPROC WINAPI ResolveGameInput(HMODULE module, LPCSTR symbol)
{
    FARPROC original = original_resolver(module,symbol);
    DWORD error = GetLastError();

    FARPROC result = SelectRoute(module,symbol,original);
    if (symbol && result == original)
        result = LegacyOutput(module,symbol,original,_ReturnAddress());
    // The DirectInput import may become available between the initial
    // XInput queries and the separate vibration lookup.
    if ((result != original || result == (FARPROC)LegacyRumble) && TsrProfileActive())
        CheckGameFactory((BYTE *)GetModuleHandleW(NULL));
    SetLastError(error);
    return result;
}

static volatile LONG supported_game;
int TsrProfileActive(void)
{
    return InterlockedCompareExchange(&supported_game,0,0) != 0;
}

static void TryAttachRoute(void)
{
    wchar_t path[MAX_PATH];
    DWORD length = GetModuleFileNameW(NULL,path,ARRAYSIZE(path));
    const wchar_t *file = length && length < ARRAYSIZE(path) ? wcsrchr(path,92) : NULL;
    if (!file || lstrcmpiW(file+1,L"GameApp_PcDx11_x64Final.exe")) return;
    BYTE *base = (BYTE *)GetModuleHandleW(NULL);
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)base;
    if (!base || dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 || dos->e_lfanew > 0x1000)
        return;
    const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
        nt->FileHeader.TimeDateStamp != 0x6167f84d || nt->OptionalHeader.SizeOfImage != 0x15baf000 ||
        nt->OptionalHeader.CheckSum != 0x15a91f2c)
        return;


    const HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
    FARPROC expected = kernel ? GetProcAddress(kernel, "GetProcAddress") : NULL;
    if (!expected) return;
    static const DWORD resolver_slots[] = {0x834348, 0x15b545c8};
    for (unsigned i = 0; i < ARRAYSIZE(resolver_slots); ++i) {
        FARPROC volatile *slot = (FARPROC volatile *)(base + resolver_slots[i]);
        MEMORY_BASIC_INFORMATION info;
        if (!VirtualQuery((void *)slot, &info, sizeof(info)) || info.AllocationBase != base ||
            info.State != MEM_COMMIT || (info.Protect != PAGE_READONLY && info.Protect != PAGE_READWRITE) ||
            (uintptr_t)(slot + 1) > (uintptr_t)info.BaseAddress + info.RegionSize || *slot != expected)
            continue;
        DWORD old_protection;
        if (!VirtualProtect((void *)slot, sizeof(*slot), PAGE_READWRITE, &old_protection)) continue;
        InterlockedCompareExchangePointer((void *volatile *)&original_resolver, (void *)expected, NULL);
        void *prior = InterlockedCompareExchangePointer((void *volatile *)slot, (void *)ResolveGameInput, (void *)expected);
        if (prior == (void *)expected)
            InterlockedExchange(&supported_game,1);
        DWORD ignored;
        VirtualProtect((void *)slot, sizeof(*slot), old_protection, &ignored);
    }
    if (TsrProfileActive()) CheckGameFactory(base);
}

void AttachTeamSonicXInput(void)
{
    TryAttachRoute();
}

__declspec(dllexport) DWORD WINAPI TsrControllerSlots(USHORT vendor, USHORT product)
{
    if (!TsrProfileActive() || !vendor || !product ||
        !InterlockedCompareExchangePointer(&providers[State],NULL,NULL) ||
        !InterlockedCompareExchangePointer(&providers[Caps],NULL,NULL))
        return 0;
    return BridgeControllerMask(vendor, product);
}
