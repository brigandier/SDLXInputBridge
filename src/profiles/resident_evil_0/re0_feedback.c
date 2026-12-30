#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include "re0_feedback.h"
#include "core/controller_led.h"

// Steam build 17178773. Relative addresses describe this executable only.
enum {
    RE0_TIMESTAMP = 0x6799d40f,
    RE0_IMAGE_SIZE = 0xa66000,
    RE0_CHECKSUM = 0x9ff585,
    RE0_PLAYER_MANAGER_RVA = 0x9cbf3c,
    RE0_HEALTH_GETTER_RVA = 0x122df0,
    RE0_ACTIVE_UNIT_OFFSET = 0x2c,
    RE0_CHARACTER_ID_OFFSET = 0x100,
    RE0_HP_OFFSET = 0x1030,
    RE0_CONDITION_OFFSET = 0x68c4,
    RE0_REBECCA = 3,
    RE0_BILLY = 5,
    RE0_POISON_BIT = 1,
    RE0_LED_INTERVAL_MS = 100,
    RE0_LAYOUT_RETRY_MS = 1000
};

enum HealthLight { NO_PLAYER_UNSET = -1, NO_PLAYER, HEALTHY, HURT, INJURED, CRITICAL, POISONED };

static const Uint8 light_colors[][3] = {
    [NO_PLAYER] = {0, 0, 64},
    [HEALTHY] = {0, 128, 20},
    [HURT] = {150, 110, 0},
    [INJURED] = {170, 42, 0},
    [CRITICAL] = {165, 0, 0},
    [POISONED] = {115, 0, 155}
};

// The bridge calls the profile while it holds the controller slot lock.
static uintptr_t game_image;
static bool layout_verified;
static bool controller_supports_led;
static Uint64 next_sample;
static enum HealthLight last_light;

static bool ReadField(uintptr_t object, unsigned int offset, void *out, SIZE_T size)
{
    if (object < 0x10000u || object > UINTPTR_MAX - offset)
        return false;
    SIZE_T read = 0;
    return ReadProcessMemory(GetCurrentProcess(), (const void *)(object + offset), out, size, &read) &&
        read == size;
}

void ConfigureResidentEvil0Feedback(void)
{
    WCHAR path[MAX_PATH];
    DWORD length = GetModuleFileNameW(NULL, path, ARRAYSIZE(path));
    if (!length || length >= ARRAYSIZE(path))
        return;
    while (length && path[length - 1] != L'\\')
        --length;
    if (lstrcmpiW(path + length, L"re0hd.exe"))
        return;

    const uintptr_t image = (uintptr_t)GetModuleHandleW(NULL);
    IMAGE_DOS_HEADER dos;
    IMAGE_NT_HEADERS32 nt;
    if (!ReadField(image, 0, &dos, sizeof(dos)) || dos.e_magic != IMAGE_DOS_SIGNATURE ||
        dos.e_lfanew < (LONG)sizeof(dos) || dos.e_lfanew > 0x1000 ||
        !ReadField(image, (unsigned int)dos.e_lfanew, &nt, sizeof(nt)) ||
        nt.Signature != IMAGE_NT_SIGNATURE || nt.FileHeader.Machine != IMAGE_FILE_MACHINE_I386 ||
        nt.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC ||
        nt.FileHeader.TimeDateStamp != RE0_TIMESTAMP || nt.OptionalHeader.SizeOfImage != RE0_IMAGE_SIZE ||
        nt.OptionalHeader.CheckSum != RE0_CHECKSUM)
        return;
    game_image = image;
}

static bool VerifyLayout(void)
{
    // The Steam build may still be starting when the DLL is first loaded.
    static const BYTE health_getter[] = {0x8b, 0x81, 0x30, 0x10, 0x00, 0x00, 0xc3};
    BYTE actual[sizeof(health_getter)];
    return ReadField(game_image, RE0_HEALTH_GETTER_RVA, actual, sizeof(actual)) &&
        memcmp(actual, health_getter, sizeof(actual)) == 0;
}

static enum HealthLight ReadActiveHealth(void)
{
    uint32_t manager, unit, active_unit, character, condition;
    int32_t hp;
    if (!ReadField(game_image, RE0_PLAYER_MANAGER_RVA, &manager, sizeof(manager)) ||
        !ReadField(manager, RE0_ACTIVE_UNIT_OFFSET, &unit, sizeof(unit)) ||
        !ReadField(unit, RE0_CHARACTER_ID_OFFSET, &character, sizeof(character)) ||
        (character != RE0_REBECCA && character != RE0_BILLY) ||
        !ReadField(unit, RE0_HP_OFFSET, &hp, sizeof(hp)) ||
        !ReadField(unit, RE0_CONDITION_OFFSET, &condition, sizeof(condition)) ||
        !ReadField(manager, RE0_ACTIVE_UNIT_OFFSET, &active_unit, sizeof(active_unit)) ||
        active_unit != unit)
        return NO_PLAYER;

    const int32_t maximum_hp = character == RE0_REBECCA ? 150 : 250;
    if (hp < -1 || hp > maximum_hp)
        return NO_PLAYER;
    if (hp <= 0)
        return CRITICAL;
    if (condition & RE0_POISON_BIT)
        return POISONED;

    // LED bands use the current character's maximum HP.
    const int32_t percentage = 100 * hp / maximum_hp;
    if (percentage >= 70)
        return HEALTHY;
    if (percentage >= 50)
        return HURT;
    return percentage > 25 ? INJURED : CRITICAL;
}

void ConnectResidentEvil0Feedback(SDL_Gamepad *pad, unsigned int index)
{
    if (!game_image || index != 0)
        return;
    controller_supports_led = GamepadHasRgbLed(pad);
    next_sample = 0;
    // The first sample, including a menu without a player, has not been sent yet.
    last_light = NO_PLAYER_UNSET;
}

void UpdateResidentEvil0Feedback(SDL_Gamepad *pad, unsigned int index, Uint64 now)
{
    if (index != 0 || !controller_supports_led || now < next_sample)
        return;
    if (!layout_verified) {
        if (!VerifyLayout()) {
            next_sample = now + RE0_LAYOUT_RETRY_MS;
            return;
        }
        layout_verified = true;
    }
    next_sample = now + RE0_LED_INTERVAL_MS;
    const enum HealthLight light = ReadActiveHealth();
    if (light == last_light)
        return;
    const Uint8 *rgb = light_colors[light];
    if (SetBridgeControllerLed(pad, rgb[0], rgb[1], rgb[2]))
        last_light = light;
}
