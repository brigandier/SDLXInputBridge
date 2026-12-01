#pragma once

#include <windows.h>
#include <wchar.h>

static HMODULE LoadSystemLibrary(const WCHAR *name)
{
    WCHAR path[MAX_PATH];
    UINT length = GetSystemDirectoryW(path, ARRAYSIZE(path));
    if (!length || length >= ARRAYSIZE(path) ||
        wcscat_s(path, ARRAYSIZE(path), L"\\") ||
        wcscat_s(path, ARRAYSIZE(path), name))
        return NULL;

    return LoadLibraryExW(path, NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
}
