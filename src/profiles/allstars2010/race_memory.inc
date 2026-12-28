#include "race_gate.h"
#include <bcrypt.h>

enum {
    RACE_GLOBALS_RVA = 0x8f7a50,
    RACE_SESSION_POINTER_RVA = 0x8f7a70,
    RACE_CLOCK_RVA = 0x8f7a80,
    COUNTDOWN_CLOCK_RVA = 0x8f7a8c,
    RACER_MANAGER_POINTER_RVA = 0x829fc0,
    FRONTEND_TOP_POINTER_RVA = 0x912354,
    FRONTEND_ACTIVE_RVA = 0x912384
};

static uintptr_t race_image;
static struct RaceClock race_clock;
static ULONGLONG race_next_sample;
static bool race_active;

static bool ReadRaceMemory(uintptr_t address, void *data, size_t length)
{
    SIZE_T bytes = 0;
    return address >= 0x10000 && address <= UINTPTR_MAX - length &&
        ReadProcessMemory(GetCurrentProcess(), (const void *)address, data, length, &bytes) && bytes == length;
}

static bool MatchesMetalHangarR7(const wchar_t *path)
{
    static const uint8_t expected[32] = {
        0x45, 0xed, 0xb1, 0x58, 0x08, 0xdb, 0xfb, 0x3b, 0x4e, 0xdd, 0xb5, 0xae, 0x93, 0xe2, 0xf5, 0x57,
        0xb2, 0xa6, 0x4f, 0xec, 0x14, 0x26, 0x81, 0xe9, 0x09, 0x20, 0x85, 0x87, 0xba, 0xe6, 0x7e, 0xac
    };
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
        FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return false;

    BCRYPT_ALG_HANDLE algorithm = NULL;
    BCRYPT_HASH_HANDLE hash = NULL;
    uint8_t digest[sizeof(expected)];
    uint8_t buffer[16384];
    DWORD count;
    LARGE_INTEGER size;
    bool matches = false;
    if (GetFileSizeEx(file, &size) && size.QuadPart == 3154944 &&
        BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, NULL, 0)) &&
        BCRYPT_SUCCESS(BCryptCreateHash(algorithm, &hash, NULL, 0, NULL, 0, 0))) {
        while (ReadFile(file, buffer, sizeof(buffer), &count, NULL)) {
            if (!count) {
                matches = BCRYPT_SUCCESS(BCryptFinishHash(hash, digest, sizeof(digest), 0)) &&
                    memcmp(digest, expected, sizeof(expected)) == 0;
                break;
            }
            if (!BCRYPT_SUCCESS(BCryptHashData(hash, buffer, count, 0)))
                break;
        }
    }
    if (hash)
        BCryptDestroyHash(hash);
    if (algorithm)
        BCryptCloseAlgorithmProvider(algorithm, 0);
    CloseHandle(file);
    return matches;
}

static bool MatchesAllStarsBuild(uintptr_t image, const wchar_t *path)
{
    IMAGE_DOS_HEADER dos;
    if (!ReadRaceMemory(image, &dos, sizeof(dos)) || dos.e_magic != IMAGE_DOS_SIGNATURE ||
        dos.e_lfanew < sizeof(dos) || dos.e_lfanew > 0x1000)
        return false;
    IMAGE_NT_HEADERS32 nt;
    if (!ReadRaceMemory(image + (unsigned int)dos.e_lfanew, &nt, sizeof(nt)) ||
        nt.Signature != IMAGE_NT_SIGNATURE || nt.FileHeader.Machine != IMAGE_FILE_MACHINE_I386 ||
        nt.FileHeader.TimeDateStamp != 0x4b700995 || nt.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC ||
        nt.OptionalHeader.AddressOfEntryPoint != 0x249111)
        return false;
    const DWORD image_size = nt.OptionalHeader.SizeOfImage;
    if (image_size != 0xaf8000 && (image_size != 0xb02000 || !MatchesMetalHangarR7(path)))
        return false;

    static const struct { unsigned int rva; uint8_t code[8]; } anchors[] = {
        {0x9b580,  {0x53, 0x56, 0x57, 0x8b, 0xf1, 0x33, 0xff, 0x39}},
        {0xcbbb0,  {0xa1, 0x8c, 0x7a, 0xcf, 0x00, 0x83, 0xc0, 0x01}},
        {0xcc130,  {0xa1, 0x58, 0x7a, 0xcf, 0x00, 0xc3, 0xcc, 0xcc}},
        {0xccd10,  {0x8b, 0x44, 0x24, 0x04, 0x8b, 0x0d, 0x78, 0x7a}},
        {0xd4260,  {0x83, 0x3d, 0xf0, 0x24, 0xd1, 0x00, 0x00, 0x0f}},
        {0x1b3030, {0x8b, 0x0d, 0xc0, 0x9f, 0xc2, 0x00, 0x83, 0xec}}
    };
    for (unsigned int i = 0; i < ARRAYSIZE(anchors); ++i) {
        uint8_t code[sizeof(anchors[i].code)];
        if (!ReadRaceMemory(image + anchors[i].rva, code, sizeof(code)) ||
            memcmp(code, anchors[i].code, sizeof(code)) != 0)
            return false;
    }
    race_image = image;
    return true;
}

static bool ReadRaceObject(unsigned int pointer_rva, uintptr_t offset, void *data, size_t length)
{
    uint32_t object;
    return ReadRaceMemory(race_image + pointer_rva, &object, sizeof(object)) &&
        object >= 0x10000 && !(object & 3u) && object <= UINTPTR_MAX - offset &&
        ReadRaceMemory((uintptr_t)object + offset, data, length);
}

static struct RaceFrame ReadAllStarsRaceFrame(void)
{
    struct RaceFrame frame = {0};
    uint8_t running, frontend;
    uint32_t counts[2];
    if (!ReadRaceObject(RACE_SESSION_POINTER_RVA, 4, &frame.phase, sizeof(frame.phase)) ||
        (frame.phase != ALL_STARS_COUNTDOWN_PHASE && frame.phase != ALL_STARS_RACE_PHASE &&
            frame.phase != ALL_STARS_FINISHING_PHASE) ||
        !ReadRaceMemory(race_image + FRONTEND_ACTIVE_RVA, &frontend, sizeof(frontend)) || !frontend ||
        !ReadRaceObject(FRONTEND_TOP_POINTER_RVA, 0xd4, &frame.screen, sizeof(frame.screen)) ||
        !ReadRaceObject(RACER_MANAGER_POINTER_RVA, 0x1100, counts, sizeof(counts)))
        return (struct RaceFrame){0};
    if (frame.phase == ALL_STARS_COUNTDOWN_PHASE) {
        uint32_t countdown[2];
        if (!ReadRaceMemory(race_image + COUNTDOWN_CLOCK_RVA, countdown, sizeof(countdown)))
            return (struct RaceFrame){0};
        frame.counter = countdown[0];
        frame.countdown_limit = countdown[1];
    } else {
        if (!ReadRaceMemory(race_image + RACE_GLOBALS_RVA + 4, &running, sizeof(running)) || running != 1 ||
            !ReadRaceMemory(race_image + RACE_CLOCK_RVA, &frame.counter, sizeof(frame.counter)))
            return (struct RaceFrame){0};
        frame.running = true;
    }
    frame.racers = counts[0];
    frame.humans = counts[1];
    return frame;
}

static bool StarsRaceActive(ULONGLONG now, bool focused)
{
    if (!focused) {
        race_clock = (struct RaceClock){0};
        race_next_sample = 0;
        race_active = false;
    } else if (now >= race_next_sample) {
        race_next_sample = now + 16;
        race_active = AllStarsRaceGate(&race_clock, ReadAllStarsRaceFrame(), now);
    }
    return race_active;
}
