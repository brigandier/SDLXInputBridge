#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdbool.h>
#include <stdint.h>

enum { PERSONA_IMAGE_SIZE = 0x18133000 };

static inline const BYTE *Persona5SteamImage(void)
{
    const BYTE *image = (const BYTE *)GetModuleHandleW(NULL);
    if (!image)
        return NULL;
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)image;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE ||
        dos->e_lfanew < (LONG)sizeof(*dos) || dos->e_lfanew >= 0x1000)
        return NULL;

    // Persona 5 Royal, Steam build 15515071.
    const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)(image + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE ||
        nt->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 ||
        nt->FileHeader.TimeDateStamp != 0x66c8661a ||
        nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
        nt->OptionalHeader.SizeOfImage != PERSONA_IMAGE_SIZE ||
        nt->OptionalHeader.CheckSum != 0x1798bbda)
        return NULL;
    return image;
}

static inline bool Persona5Read(uintptr_t object, unsigned int offset, void *out, SIZE_T size)
{
    if (object < 0x10000u || object > UINTPTR_MAX - offset)
        return false;
    SIZE_T read;
    return ReadProcessMemory(GetCurrentProcess(), (const void *)(object + offset), out, size, &read) &&
        read == size;
}

static inline uintptr_t Persona5ReadPointer(uintptr_t object, unsigned int offset)
{
    uintptr_t pointer;
    return Persona5Read(object, offset, &pointer, sizeof(pointer)) ? pointer : 0;
}
