#pragma once

#include <windows.h>

namespace bridge::desktop {
#ifdef _WIN64
inline constexpr auto overlay_name = L"gameoverlayrenderer64.dll";
inline constexpr auto steam_api_name = L"steam_api64.dll";
#else
inline constexpr auto overlay_name = L"gameoverlayrenderer.dll";
inline constexpr auto steam_api_name = L"steam_api.dll";
#endif

inline bool IsGameWindow(HWND window)
{
    DWORD owner = 0;
    GetWindowThreadProcessId(window, &owner);
    return owner == GetCurrentProcessId() && IsWindowVisible(window) && !IsIconic(window);
}

using OverlayQuery = bool (__cdecl *)();

inline bool QueryOverlay(HMODULE overlay, const char *name)
{
    const auto query = reinterpret_cast<OverlayQuery>(GetProcAddress(overlay, name));
    return query && query();
}
} // namespace bridge::desktop
