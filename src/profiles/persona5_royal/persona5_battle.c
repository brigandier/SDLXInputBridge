#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <MinHook.h>
#include <stdint.h>
#include <string.h>
#include "persona5_battle.h"

// Steam build 15515071.
enum {
    PERSONA_BATTLE_GUI_CALLBACK_RVA = 0x7c8370,
    PERSONA_BATTLE_GUI_VTABLE_RVA = 0x19872a8,
    PERSONA_COMMAND_FLAGS_RVA = 0x91377a,
    PERSONA_COMMAND_PORTRAIT_RVA = 0x915993,
    PERSONA_CURRENT_CHARACTER_RVA = 0xb297f2,
    PERSONA_TURN_LIST_VTABLE_RVA = 0x1987358,
    PERSONA_PLAYER_UNIT_VTABLE_RVA = 0x1987a78,
    PERSONA_IMAGE_SIZE = 0x18133000,
    PERSONA_TASK_GUI_OFFSET = 0x48,
    PERSONA_GUI_FLAGS_OFFSET = 0x26c,
    PERSONA_COMMAND_SWITCHED_OFFSET = 0x590,
    PERSONA_COMMAND_CHARACTER_OFFSET = 0x592,
    PERSONA_GUI_TURN_LIST_OFFSET = 0x80,
    PERSONA_TURN_LIST_HEAD_OFFSET = 0x10,
    PERSONA_TURN_LIST_PRIORITY_HEAD_OFFSET = 0x50,
    PERSONA_TURN_LIST_PRIORITY_COUNT_OFFSET = 0x60,
    PERSONA_TURN_NODE_VALUE_OFFSET = 0x28,
    PERSONA_TURN_ENTRY_UNIT_OFFSET = 0x30,
    PERSONA_UNIT_DEFINITION_OFFSET = 0x10,
    PERSONA_UNIT_DEFINITION_ID_OFFSET = 0x08,
    PERSONA_COMMAND_BUSY = 0x40,
    PERSONA_COMMAND_MAX_AGE_MS = 200
};

typedef int (*BattleGuiCallback)(const BYTE *task);

static BattleGuiCallback original_battle_gui;
static uintptr_t battle_image;
static INIT_ONCE battle_once = INIT_ONCE_STATIC_INIT;
static volatile LONG battle_attempted;
static volatile LONG64 battle_sample;

static bool ReadBattleField(uintptr_t object, unsigned int offset, void *out, SIZE_T size)
{
    if (object < 0x10000u || object > UINTPTR_MAX - offset)
        return false;
    SIZE_T read;
    return ReadProcessMemory(GetCurrentProcess(), (const void *)(object + offset), out, size, &read) &&
        read == size;
}

static uintptr_t ReadBattlePointer(uintptr_t object, unsigned int offset)
{
    uintptr_t pointer;
    return ReadBattleField(object, offset, &pointer, sizeof(pointer)) ? pointer : 0;
}

static unsigned int ReadInitialCharacter(const BYTE *gui)
{
    // The current-character script command takes the first unit in the turn list.
    const uintptr_t list = ReadBattlePointer((uintptr_t)gui, PERSONA_GUI_TURN_LIST_OFFSET);
    uint32_t priority_turns;
    if (ReadBattlePointer(list, 0) != battle_image + PERSONA_TURN_LIST_VTABLE_RVA ||
        !ReadBattleField(list, PERSONA_TURN_LIST_PRIORITY_COUNT_OFFSET, &priority_turns, sizeof(priority_turns)))
        return 0;

    const uintptr_t node = ReadBattlePointer(list, priority_turns ?
        PERSONA_TURN_LIST_PRIORITY_HEAD_OFFSET : PERSONA_TURN_LIST_HEAD_OFFSET);
    const uintptr_t turn = ReadBattlePointer(node, PERSONA_TURN_NODE_VALUE_OFFSET);
    const uintptr_t unit = ReadBattlePointer(turn, PERSONA_TURN_ENTRY_UNIT_OFFSET);
    if (ReadBattlePointer(unit, 0) != battle_image + PERSONA_PLAYER_UNIT_VTABLE_RVA)
        return 0;

    const uintptr_t definition = ReadBattlePointer(unit, PERSONA_UNIT_DEFINITION_OFFSET);
    uint32_t character;
    if (definition < battle_image ||
        definition - battle_image > PERSONA_IMAGE_SIZE - PERSONA_UNIT_DEFINITION_ID_OFFSET - sizeof(character) ||
        !ReadBattleField(definition, PERSONA_UNIT_DEFINITION_ID_OFFSET, &character, sizeof(character)))
        return 0;
    return character <= 10 ? character : 0;
}

static unsigned int ReadCommandCharacter(const BYTE *task)
{
    const BYTE *gui;
    memcpy(&gui, task + PERSONA_TASK_GUI_OFFSET, sizeof(gui));
    if (!gui)
        return 0;

    uintptr_t vtable;
    memcpy(&vtable, gui, sizeof(vtable));
    if (vtable != battle_image + PERSONA_BATTLE_GUI_VTABLE_RVA)
        return 0;

    uint32_t flags;
    memcpy(&flags, gui + PERSONA_GUI_FLAGS_OFFSET, sizeof(flags));
    if (flags & PERSONA_COMMAND_BUSY)
        return 0;

    // The portrait is initialized to Joker even when another ally starts.
    if (gui[PERSONA_COMMAND_SWITCHED_OFFSET] == 0)
        return ReadInitialCharacter(gui);

    uint16_t character;
    memcpy(&character, gui + PERSONA_COMMAND_CHARACTER_OFFSET, sizeof(character));
    return character <= 10 ? character : 0;
}

static int ObserveBattleGui(const BYTE *task)
{
    const unsigned int character = ReadCommandCharacter(task);
    const ULONGLONG observed = GetTickCount64();
    InterlockedExchange64(&battle_sample, (LONG64)((observed << 8) | character));
    return original_battle_gui(task);
}

static BOOL CALLBACK InstallBattleObserver(PINIT_ONCE once, PVOID parameter, PVOID *context)
{
    (void)once;
    (void)parameter;
    (void)context;

    const BYTE *image = (const BYTE *)GetModuleHandleW(NULL);
    if (!image)
        return TRUE;
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)image;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE ||
        dos->e_lfanew < (LONG)sizeof(*dos) || dos->e_lfanew >= 0x1000)
        return TRUE;
    const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)(image + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE ||
        nt->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 ||
        nt->FileHeader.TimeDateStamp != 0x66c8661a ||
        nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
        nt->OptionalHeader.SizeOfImage != PERSONA_IMAGE_SIZE ||
        nt->OptionalHeader.CheckSum != 0x1798bbda)
        return TRUE;

    static const BYTE entry[] = {
        0x48, 0x83, 0xec, 0x28, 0x48, 0x8b, 0x49, 0x48, 0xe8, 0x13, 0xcc, 0x14, 0x00,
        0x33, 0xc0, 0x48, 0x83, 0xc4, 0x28, 0xc3
    };
    static const BYTE flags[] = {0x8b, 0x86, 0x6c, 0x02, 0x00, 0x00, 0xa8, 0x40};
    static const BYTE portrait[] = {0x0f, 0xb7, 0x86, 0x92, 0x05, 0x00, 0x00};
    static const BYTE current_character[] = {0x49, 0x8b, 0x40, 0x10, 0x8b, 0x70, 0x08};
    LPVOID target = (LPVOID)(image + PERSONA_BATTLE_GUI_CALLBACK_RVA);
    if (memcmp(target, entry, sizeof(entry)) ||
        memcmp(image + PERSONA_COMMAND_FLAGS_RVA, flags, sizeof(flags)) ||
        memcmp(image + PERSONA_COMMAND_PORTRAIT_RVA, portrait, sizeof(portrait)) ||
        memcmp(image + PERSONA_CURRENT_CHARACTER_RVA, current_character, sizeof(current_character)))
        return TRUE;

    const MH_STATUS initialized = MH_Initialize();
    if (initialized != MH_OK && initialized != MH_ERROR_ALREADY_INITIALIZED)
        return TRUE;
    if (MH_CreateHook(target, (LPVOID)ObserveBattleGui, (LPVOID *)&original_battle_gui) != MH_OK)
        return TRUE;

    HMODULE self;
    battle_image = (uintptr_t)image;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            (LPCWSTR)(const void *)ObserveBattleGui, &self) ||
        MH_EnableHook(target) != MH_OK)
        MH_RemoveHook(target);
    return TRUE;
}

bool Persona5BattleObserverAttempted(void)
{
    return InterlockedCompareExchange(&battle_attempted, 0, 0) != 0;
}

void EnablePersona5BattleObserver(void)
{
    InitOnceExecuteOnce(&battle_once, InstallBattleObserver, NULL, NULL);
    InterlockedExchange(&battle_attempted, 1);
}

unsigned int Persona5CommandCharacter(void)
{
    const ULONGLONG sample = (ULONGLONG)InterlockedCompareExchange64(&battle_sample, 0, 0);
    if (GetTickCount64() - (sample >> 8) > PERSONA_COMMAND_MAX_AGE_MS)
        return 0;
    return (unsigned int)(sample & 0xff);
}
