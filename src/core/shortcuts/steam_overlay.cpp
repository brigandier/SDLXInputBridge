#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <initializer_list>
#include "steam_overlay.h"
#include "steam_window.h"
#ifdef XINPUT_BRIDGE_HAS_GAMEINPUT_GUIDE
#include <gameinput.h>
#include "core/xinput/system_library.h"
#endif

namespace {
using namespace bridge::desktop;

bool IsSteamOverlayActive(HMODULE overlay)
{
    return QueryOverlay(overlay, "SteamOverlayIsUsingGamepad") ||
           QueryOverlay(overlay, "SteamOverlayIsUsingKeyboard");
}

bool ActivateSteamOverlay()
{
    const HMODULE steam = GetModuleHandleW(steam_api_name);
    if (!steam)
        return false;
    using GetFriends = void *(__cdecl *)();
    using Activate = void (__cdecl *)(void *, const char *);
    const auto get = reinterpret_cast<GetFriends>(GetProcAddress(steam, "SteamAPI_SteamFriends_v017"));
    const auto activate = reinterpret_cast<Activate>(
        GetProcAddress(steam, "SteamAPI_ISteamFriends_ActivateGameOverlay"));
    if (get && activate) {
        if (void *friends = get()) {
            activate(friends, "friends");
            return true;
        }
    }
    return false;
}

struct OverlayJob {
    HWND window;
    HMODULE module;
    bool was_active;
    bool xbox_guide;
};

OverlayJob overlay_job;
volatile LONG overlay_in_progress;

void ToggleSteamOverlay(const OverlayJob &job)
{
    const HMODULE overlay = GetModuleHandleW(overlay_name);
    if (!overlay || GetAncestor(GetForegroundWindow(), GA_ROOT) != job.window ||
        !IsGameWindow(job.window) || !QueryOverlay(overlay, "IsOverlayEnabled"))
        return;
    // Steam may already have handled this press while the worker was waiting.
    if (IsSteamOverlayActive(overlay) != job.was_active ||
        (!job.was_active && ActivateSteamOverlay()))
        return;

    // Steamworks can open the overlay. Shift+Tab also closes it.
    for (const int key : {VK_SHIFT, VK_CONTROL, VK_MENU, VK_LWIN, VK_RWIN, VK_TAB}) {
        if (GetAsyncKeyState(key) & 0x8000)
            return;
    }
    INPUT keys[2]{};
    keys[0].type = keys[1].type = INPUT_KEYBOARD;
    keys[0].ki.wVk = VK_LSHIFT;
    keys[1].ki.wVk = VK_TAB;
    const UINT sent = SendInput(ARRAYSIZE(keys), keys, sizeof(INPUT));
    if (!sent)
        return;
    Sleep(55);
    for (UINT i = sent; i > 0; --i) {
        keys[i - 1].ki.dwFlags = KEYEVENTF_KEYUP;
        SendInput(1, &keys[i - 1], sizeof(INPUT));
    }
}

#ifdef XINPUT_BRIDGE_HAS_GAMEINPUT_GUIDE
// Steam can consume subsequent Xbox Guide presses before they reach SDL's XInput backend.
class XboxGuideListener {
public:
    XboxGuideListener() = default;
    XboxGuideListener(const XboxGuideListener &) = delete;
    XboxGuideListener &operator=(const XboxGuideListener &) = delete;

    bool Start()
    {
        module = LoadSystemLibrary(L"GameInput.dll");
        const auto create = module ? reinterpret_cast<decltype(&GameInputCreate)>(
            GetProcAddress(module, "GameInputCreate")) : nullptr;
        IGameInput *base = nullptr;
        if (!create || FAILED(create(&base)))
            return false;
        const HRESULT query = base->QueryInterface(__uuidof(IGameInput), reinterpret_cast<void **>(&api));
        base->Release();
        if (FAILED(query))
            return false;

        press = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        registered = press && SUCCEEDED(api->RegisterSystemButtonCallback(
            nullptr, GameInputSystemButtonGuide, this, OnGuide, &token));
        return registered;
    }

    ~XboxGuideListener()
    {
        if (registered) {
            api->StopCallback(token);
            // Wait for callbacks to finish before destroying their context and event.
            while (!api->UnregisterCallback(token, 1000000)) {}
        }
        if (press)
            CloseHandle(press);
        if (api)
            api->Release();
        if (module)
            FreeLibrary(module);
    }

    void WatchOverlay(const OverlayJob &job)
    {
        constexpr DWORD check_interval_ms = 25;
        const ULONGLONG deadline = GetTickCount64() + 1000;
        bool opened = false;
        while (GetAncestor(GetForegroundWindow(), GA_ROOT) == job.window && IsGameWindow(job.window)) {
            const HMODULE overlay = GetModuleHandleW(overlay_name);
            if (!overlay || !QueryOverlay(overlay, "IsOverlayEnabled"))
                return;
            if (!IsSteamOverlayActive(overlay)) {
                if (opened || GetTickCount64() >= deadline)
                    return;
                Sleep(check_interval_ms);
                continue;
            }
            if (!opened) {
                opened = true;
                InterlockedExchange(&armed, 1);
            }
            const DWORD wait = WaitForSingleObject(press, check_interval_ms);
            if (wait == WAIT_FAILED)
                return;
            if (wait != WAIT_OBJECT_0 || InterlockedCompareExchange(&overlay_in_progress, 1, 0))
                continue;
            ToggleSteamOverlay({job.window, job.module, true, true});
            InterlockedExchange(&overlay_in_progress, 0);
        }
    }

private:
    static void CALLBACK OnGuide(GameInputCallbackToken, void *context, IGameInputDevice *device,
                                 uint64_t, GameInputSystemButtons current, GameInputSystemButtons previous)
    {
        auto &listener = *static_cast<XboxGuideListener *>(context);
        if (!(current & GameInputSystemButtonGuide) || (previous & GameInputSystemButtonGuide) ||
            !InterlockedCompareExchange(&listener.armed, 0, 0))
            return;
        const GameInputDeviceInfo *info = device->GetDeviceInfo();
        if (info && info->vendorId == 0x045e)
            SetEvent(listener.press);
    }

    HMODULE module = nullptr;
    IGameInput *api = nullptr;
    HANDLE press = nullptr;
    GameInputCallbackToken token{};
    volatile LONG armed = 0;
    bool registered = false;
};
#endif

void RunOverlayJob(const OverlayJob &job)
{
#ifdef XINPUT_BRIDGE_HAS_GAMEINPUT_GUIDE
    XboxGuideListener xbox_guide;
    const bool watch = job.xbox_guide && !job.was_active && xbox_guide.Start();
#endif
    // Give Steam's own Guide handling time to take focus before sending a shortcut.
    Sleep(90);
    ToggleSteamOverlay(job);
    InterlockedExchange(&overlay_in_progress, 0);
#ifdef XINPUT_BRIDGE_HAS_GAMEINPUT_GUIDE
    if (watch)
        xbox_guide.WatchOverlay(job);
#endif
}

DWORD WINAPI OverlayWorker(void *)
{
    const OverlayJob job = overlay_job;
    RunOverlayJob(job);
    FreeLibraryAndExitThread(job.module, 0);
}

} // namespace

extern "C" void RequestBridgeSteamOverlay(bool xbox_guide)
{
    const HWND window = GetAncestor(GetForegroundWindow(), GA_ROOT);
    const HMODULE overlay = GetModuleHandleW(bridge::desktop::overlay_name);
    if (!bridge::desktop::IsGameWindow(window) || !overlay ||
        !bridge::desktop::QueryOverlay(overlay, "IsOverlayEnabled") ||
        InterlockedCompareExchange(&overlay_in_progress, 1, 0))
        return;

    HMODULE self = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
            reinterpret_cast<LPCWSTR>(&overlay_job), &self)) {
        overlay_job = {window, self, IsSteamOverlayActive(overlay), xbox_guide};
        if (const HANDLE worker = CreateThread(nullptr, 0, OverlayWorker, nullptr, 0, nullptr)) {
            CloseHandle(worker);
            return;
        }
        FreeLibrary(self);
    }
    InterlockedExchange(&overlay_in_progress, 0);
}
