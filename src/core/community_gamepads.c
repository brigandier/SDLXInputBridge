#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <SDL3/SDL.h>
#include "community_gamepads.h"

static const int resource_anchor = 0;

void LoadCommunityGamepadMappings(void)
{
    HMODULE module;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)&resource_anchor, &module))
        return;

    HRSRC resource = FindResourceW(module, MAKEINTRESOURCEW(BRIDGE_COMMUNITY_GAMEPAD_DB), (LPCWSTR)RT_RCDATA);
    HGLOBAL loaded = resource ? LoadResource(module, resource) : NULL;
    const void *data = loaded ? LockResource(loaded) : NULL;
    const size_t size = data ? SizeofResource(module, resource) : 0;
    if (!size || size == SIZE_MAX)
        return;

    char *buffer = SDL_malloc(size + 1);
    if (!buffer)
        return;
    SDL_memcpy(buffer, data, size);
    buffer[size] = '\0';

    char *line = buffer;
    while (line < buffer + size) {
        char *next = SDL_strchr(line, '\n');
        if (next)
            *next++ = '\0';

        // Match GUID records for this target. Let SDL resolve existing
        // mappings, including its version, CRC, and driver fallbacks.
        const char *comma = SDL_strchr(line, ',');
        if (comma && comma - line == 32 && SDL_strstr(comma, ",platform:Windows,")) {
            char guid[33];
            SDL_memcpy(guid, line, 32);
            guid[32] = '\0';

            char *existing = SDL_GetGamepadMappingForGUID(SDL_StringToGUID(guid));
            if (!existing)
                SDL_AddGamepadMapping(line);
            SDL_free(existing);
        }

        if (!next)
            break;
        line = next;
    }

    SDL_free(buffer);
    SDL_ClearError();
}
