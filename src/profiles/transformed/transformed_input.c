#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <intrin.h>
#include <stddef.h>
#include <string.h>
#include <wchar.h>
#include "transformed_input.h"
#include "core/controller_slots.h"
#include "profiles/led_presets/led_presets.h"

enum {
    TRANSFORMED_IMAGE_SIZE = 0xd06000,
    TRANSFORMED_IMAGE_TIMESTAMP = 0x52d66954,
    TRANSFORMED_IMAGE_CHECKSUM = 0x8e1fa3,
    XINPUT_DETECTION_RETURN_RVA = 0x218427
};

typedef wchar_t *(__cdecl *WideSearch)(const wchar_t *, const wchar_t *);
static WideSearch original_search;
static const BYTE *game_image;
static bool transformed_process;

static bool ReadDeviceHex(const wchar_t *field, uint16_t *value)
{
    unsigned result = 0;
    for (unsigned i = 0; i < 4; ++i) {
        const wchar_t ch = field[i];
        if (ch >= L'0' && ch <= L'9')
            result = (result << 4) | (ch - L'0');
        else if (ch >= L'A' && ch <= L'F')
            result = (result << 4) | (ch - L'A' + 10);
        else if (ch >= L'a' && ch <= L'f')
            result = (result << 4) | (ch - L'a' + 10);
        else
            return false;
    }
    if (field[4] != L'&' && field[4] != L'\\' && field[4] != L'\0')
        return false;
    *value = (uint16_t)result;
    return true;
}

static wchar_t *__cdecl ClassifyGameController(const wchar_t *device_id, const wchar_t *needle)
{
    wchar_t *match = original_search(device_id, needle);
    const BYTE *caller = (const BYTE *)_ReturnAddress();
    if (match || caller != game_image + XINPUT_DETECTION_RETURN_RVA || wcscmp(needle, L"IG_"))
        return match;

    // This game tests only whether the result is non-null, then checks the
    // original VID/PID against DirectInput's device. Only claim bridge slots.
    static const BYTE boolean_check[] = { 0x83, 0xc4, 0x08, 0x85, 0xc0, 0x74, 0x7c };
    if (memcmp(caller, boolean_check, sizeof(boolean_check)))
        return NULL;
    wchar_t *vendor_field = original_search(device_id, L"VID_");
    wchar_t *product_field = original_search(device_id, L"PID_");
    uint16_t vendor, product;
    if (!vendor_field || !product_field || !ReadDeviceHex(vendor_field + 4, &vendor) ||
        !ReadDeviceHex(product_field + 4, &product))
        return NULL;
    if (vendor != 0x054c && vendor != 0x057e)
        return NULL;
    return BridgeHasController(vendor, product) ? vendor_field : NULL;
}

// Each import RVA is independent of the descriptor directory. Fail closed
// on truncated records and inaccessible pages of the loaded image.
static bool ReadImageField(const BYTE *image, DWORD rva, void *data, size_t bytes)
{
    SIZE_T copied = 0;
    return rva && rva < TRANSFORMED_IMAGE_SIZE && bytes <= TRANSFORMED_IMAGE_SIZE - rva &&
        ReadProcessMemory(GetCurrentProcess(), image + rva, data, bytes, &copied) && copied == bytes;
}

static IMAGE_THUNK_DATA32 *FindSearchImport(const BYTE *image, const IMAGE_NT_HEADERS32 *nt)
{
    if (nt->OptionalHeader.NumberOfRvaAndSizes <= IMAGE_DIRECTORY_ENTRY_IMPORT ||
        nt->FileHeader.SizeOfOptionalHeader < offsetof(IMAGE_OPTIONAL_HEADER32, DataDirectory) +
            (IMAGE_DIRECTORY_ENTRY_IMPORT + 1) * sizeof(IMAGE_DATA_DIRECTORY))
        return NULL;
    const IMAGE_DATA_DIRECTORY imports = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!imports.VirtualAddress || imports.VirtualAddress >= TRANSFORMED_IMAGE_SIZE ||
        imports.Size > TRANSFORMED_IMAGE_SIZE - imports.VirtualAddress)
        return NULL;

    for (DWORD i = 0; i < imports.Size / sizeof(IMAGE_IMPORT_DESCRIPTOR); ++i) {
        IMAGE_IMPORT_DESCRIPTOR desc;
        if (!ReadImageField(image, imports.VirtualAddress + i * sizeof(desc), &desc, sizeof(desc)) || !desc.Name)
            break;
        char library[sizeof("MSVCR100.dll")];
        if (!ReadImageField(image, desc.Name, library, sizeof(library)) ||
            _strnicmp(library, "MSVCR100.dll", sizeof(library)) ||
            !desc.OriginalFirstThunk || !desc.FirstThunk || desc.FirstThunk % sizeof(DWORD))
            continue;

        DWORD name = desc.OriginalFirstThunk;
        DWORD target = desc.FirstThunk;
        while (target <= TRANSFORMED_IMAGE_SIZE - sizeof(IMAGE_THUNK_DATA32)) {
            IMAGE_THUNK_DATA32 entry;
            if (!ReadImageField(image, name, &entry, sizeof(entry)) || !entry.u1.AddressOfData)
                break;
            if (!IMAGE_SNAP_BY_ORDINAL32(entry.u1.Ordinal)) {
                BYTE symbol[offsetof(IMAGE_IMPORT_BY_NAME, Name) + sizeof("wcsstr")];
                if (ReadImageField(image, entry.u1.AddressOfData, symbol, sizeof(symbol)) &&
                    !memcmp(symbol + offsetof(IMAGE_IMPORT_BY_NAME, Name), "wcsstr", sizeof("wcsstr")))
                    return (IMAGE_THUNK_DATA32 *)(image + target);
            }
            name += sizeof(entry);
            target += sizeof(entry);
        }
    }
    return NULL;
}

void AttachTransformedProfile(void)
{
    WCHAR path[MAX_PATH];
    DWORD length = GetModuleFileNameW(NULL, path, ARRAYSIZE(path));
    if (!length || length == ARRAYSIZE(path))
        return;
    while (length && path[length - 1] != L'\\')
        --length;
    if (lstrcmpiW(path + length, L"ASN_App_PcDx9_Final.exe"))
        return;
    transformed_process = true;

    const BYTE *image = (const BYTE *)GetModuleHandleW(NULL);
    if (!image)
        return;
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)image;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 || dos->e_lfanew > 0x1000)
        return;
    const IMAGE_NT_HEADERS32 *nt = (const IMAGE_NT_HEADERS32 *)(image + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC ||
        nt->FileHeader.TimeDateStamp != TRANSFORMED_IMAGE_TIMESTAMP ||
        nt->OptionalHeader.SizeOfImage != TRANSFORMED_IMAGE_SIZE ||
        nt->OptionalHeader.CheckSum != TRANSFORMED_IMAGE_CHECKSUM)
        return;

    IMAGE_THUNK_DATA32 *target = FindSearchImport(image, nt);
    const HMODULE crt = GetModuleHandleW(L"MSVCR100.dll");
    const FARPROC original = crt ? GetProcAddress(crt, "wcsstr") : NULL;
    if (!target || !original || target->u1.Function != (DWORD)(uintptr_t)original)
        return;

    // Do not initialize SDL from DllMain. Only replace the game's own import.
    DWORD protection;
    if (VirtualProtect(target, sizeof(*target), PAGE_READWRITE, &protection)) {
        game_image = image;
        original_search = (WideSearch)original;
        InterlockedCompareExchangePointer((void *volatile *)&target->u1.Function,
            ClassifyGameController, (void *)original);
        VirtualProtect(target, sizeof(*target), protection, &protection);
    }
}

bool TransformedProfileActive(void)
{
    return transformed_process;
}

bool TransformedUsesNativeInput(void)
{
    WCHAR mode[16];
    return transformed_process &&
        GetEnvironmentVariableW(L"SONIC_SDL_XINPUT_MODE", mode, ARRAYSIZE(mode)) == 6 &&
        lstrcmpiW(mode, L"native") == 0;
}

void ConfigureTransformedController(SDL_Gamepad *pad, int index, bool default_rgb)
{
    if (!transformed_process)
        return;
    if (original_search)
        SDL_SetGamepadPlayerIndex(pad, index);
    if (default_rgb)
        ApplyLedPreset(pad, index, &racing_player_leds);
}
