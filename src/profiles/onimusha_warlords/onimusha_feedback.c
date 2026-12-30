#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include <wchar.h>
#include <stdint.h>
#include "onimusha_feedback.h"
#include "core/controller_led.h"

// Layout for Steam build 17777991.
enum {
    GAME_TIMESTAMP = 0x67cf9aee,
    GAME_IMAGE_SIZE = 0x0a66f000,
    GAME_CHECKSUM = 0x0058a4c1,
    GAME_WORK_RVA = 0x45a758,
    READ_WORK_RVA = 0x1c96f5,
    INIT_HEALTH_RVA = 0x1ca4f1,
    HEALTH_PAIR_OFFSET = 0xb9fa,
    SAMPLE_INTERVAL_MS = 100,
    LAYOUT_RETRY_MS = 1000
};

enum OnimushaLight { ONIMUSHA_NO_PLAYER_UNSET = -1, ONIMUSHA_NO_PLAYER, ONIMUSHA_HEALTHY, ONIMUSHA_HURT, ONIMUSHA_CRITICAL };

static enum OnimushaLight OnimushaHealthLight(int16_t maximum, int16_t current)
{
    if (maximum <= 0 || current < 0 || current > maximum)
        return ONIMUSHA_NO_PLAYER;
    if (current * 4 <= maximum)
        return ONIMUSHA_CRITICAL;
    return current * 10 < maximum * 7 ? ONIMUSHA_HURT : ONIMUSHA_HEALTHY;
}

static const Uint8 colors[][3] = {
    [ONIMUSHA_NO_PLAYER] = {0, 0, 64},
    [ONIMUSHA_HEALTHY] = {0, 128, 20},
    [ONIMUSHA_HURT] = {155, 90, 0},
    [ONIMUSHA_CRITICAL] = {165, 0, 0}
};

static uintptr_t game_image;
static Uint64 next_sample;
static bool layout_verified;
static bool controller_supports_rgb;
static enum OnimushaLight applied_light;

static bool ReadField(uintptr_t base, unsigned int offset, void *out, SIZE_T size)
{
    SIZE_T read = 0;
    return base >= 0x10000u && base <= UINTPTR_MAX - offset &&
        ReadProcessMemory(GetCurrentProcess(), (const void *)(base + offset), out, size, &read) &&
        read == size;
}

static uintptr_t SupportedGameImage(void)
{
    wchar_t path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(NULL, path, ARRAYSIZE(path));
    if (!length || length >= ARRAYSIZE(path))
        return 0;
    const wchar_t *leaf = wcsrchr(path, L'\\');
    if (!leaf || lstrcmpiW(leaf + 1, L"game.exe") != 0)
        return 0;

    const uintptr_t image = (uintptr_t)GetModuleHandleW(NULL);
    IMAGE_DOS_HEADER dos;
    IMAGE_NT_HEADERS64 nt;
    if (!ReadField(image, 0, &dos, sizeof(dos)) ||
        dos.e_magic != IMAGE_DOS_SIGNATURE ||
        dos.e_lfanew < (LONG)sizeof(dos) || dos.e_lfanew > 0x1000 ||
        !ReadField(image, (unsigned int)dos.e_lfanew, &nt, sizeof(nt)) ||
        nt.Signature != IMAGE_NT_SIGNATURE || nt.FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 ||
        nt.FileHeader.TimeDateStamp != GAME_TIMESTAMP ||
        nt.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
        nt.OptionalHeader.SizeOfImage != GAME_IMAGE_SIZE || nt.OptionalHeader.CheckSum != GAME_CHECKSUM)
        return 0;
    return image;
}

static bool VerifyGameLayout(void)
{
    static const BYTE read_work[] = {0x48, 0x8b, 0x05, 0x5c, 0x10, 0x29, 0x00};
    static const BYTE init_health[] = {0xc7, 0x83, 0xfa, 0xb9, 0x00, 0x00, 0x80, 0x00, 0x80, 0x00};
    BYTE actual[sizeof(init_health)];
    return ReadField(game_image, READ_WORK_RVA, actual, sizeof(read_work)) &&
        memcmp(actual, read_work, sizeof(read_work)) == 0 &&
        ReadField(game_image, INIT_HEALTH_RVA, actual, sizeof(init_health)) &&
        memcmp(actual, init_health, sizeof(init_health)) == 0;
}

void ConfigureOnimushaFeedback(void)
{
    game_image = SupportedGameImage();
}

bool OnimushaFeedbackActive(void)
{
    return game_image != 0;
}

void ConnectOnimushaFeedback(SDL_Gamepad *pad, unsigned int index, bool default_rgb)
{
    if (!game_image || index != 0)
        return;
    controller_supports_rgb = default_rgb && GamepadHasRgbLed(pad);
    next_sample = 0;
    // The first sample, including a menu without a player, has not been sent yet.
    applied_light = ONIMUSHA_NO_PLAYER_UNSET;
}

void UpdateOnimushaFeedback(SDL_Gamepad *pad, unsigned int index, Uint64 now)
{
    if (index != 0 || !controller_supports_rgb || now < next_sample)
        return;
    if (!layout_verified) {
        if (!VerifyGameLayout()) {
            next_sample = now + LAYOUT_RETRY_MS;
            return;
        }
        layout_verified = true;
    }
    next_sample = now + SAMPLE_INTERVAL_MS;

    uintptr_t work, active_work;
    int16_t pair[2] = {0, 0};
    const bool have_sample = ReadField(game_image, GAME_WORK_RVA, &work, sizeof(work)) &&
        ReadField(work, HEALTH_PAIR_OFFSET, pair, sizeof(pair)) &&
        ReadField(game_image, GAME_WORK_RVA, &active_work, sizeof(active_work)) && work == active_work;
    const enum OnimushaLight light = have_sample
        ? OnimushaHealthLight(pair[0], pair[1]) : ONIMUSHA_NO_PLAYER;
    if (applied_light == light)
        return;

    const Uint8 *rgb = colors[light];
    if (SetBridgeControllerLed(pad, rgb[0], rgb[1], rgb[2]))
        applied_light = light;
}
