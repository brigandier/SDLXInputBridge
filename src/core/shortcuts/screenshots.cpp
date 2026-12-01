#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d11.h>
#include <shlobj.h>
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>

#include <algorithm>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Storage.Streams.h>
#include "screenshots.h"
#include "steam_window.h"
#include "profiles/game_profiles.h"
#include "core/settings.h"

namespace {
using namespace bridge::desktop;
using namespace winrt::Windows::Graphics::Capture;
using namespace winrt::Windows::Graphics::DirectX;
using namespace winrt::Windows::Graphics::DirectX::Direct3D11;
using namespace winrt::Windows::Graphics::Imaging;
using namespace winrt::Windows::Storage::Streams;

bool PreferSteamHotkey()
{
#if defined(XINPUT_BRIDGE_STEAM_F12_FIRST)
    return true;
#else
    return GameProfilePrefersSteamHotkey();
#endif
}

bool TriggerSteamScreenshot()
{
    HMODULE steam = GetModuleHandleW(steam_api_name);
    if (!steam || !GetModuleHandleW(overlay_name))
        return false;

    using GetInterface = void *(__cdecl *)();
    using Trigger = void (__cdecl *)(void *);
    const auto get = reinterpret_cast<GetInterface>(
        GetProcAddress(steam, "SteamAPI_SteamScreenshots_v003"));
    const auto trigger = reinterpret_cast<Trigger>(
        GetProcAddress(steam, "SteamAPI_ISteamScreenshots_TriggerScreenshot"));
    if (get && trigger) {
        if (void *screenshots = get()) {
            trigger(screenshots);
            return true;
        }
        return false;
    }

    // Steamworks 001 and 002 export the accessor and place TriggerScreenshot
    // third in the interface, after WriteScreenshot and AddScreenshotToLibrary.
    const auto legacy_get = reinterpret_cast<GetInterface>(GetProcAddress(steam, "SteamScreenshots"));
    if (legacy_get) {
        if (void *screenshots = legacy_get()) {
            using LegacyTrigger = void (__thiscall *)(void *);
            const auto methods = *static_cast<const LegacyTrigger *const *>(screenshots);
            methods[2](screenshots);
            return true;
        }
    }
    return false;
}

bool SendSteamScreenshotHotkey(HWND window)
{
    HMODULE overlay = GetModuleHandleW(overlay_name);
    if (!overlay || GetAncestor(GetForegroundWindow(), GA_ROOT) != window)
        return false;
    if (!QueryOverlay(overlay, "IsOverlayEnabled"))
        return false;

    // Avoid combining the Steam hotkey with held modifiers or an existing F12 press.
    for (const int key : {VK_SHIFT, VK_CONTROL, VK_MENU, VK_LWIN, VK_RWIN, VK_F12}) {
        if (GetAsyncKeyState(key) & 0x8000)
            return false;
    }
    INPUT input{};
    input.type = INPUT_KEYBOARD;
    input.ki.wVk = VK_F12;
    const auto scan = MapVirtualKeyW(VK_F12, MAPVK_VK_TO_VSC);
    if (scan) {
        input.ki.wVk = 0;
        input.ki.wScan = static_cast<WORD>(scan);
        input.ki.dwFlags = KEYEVENTF_SCANCODE;
    }
    if (!SendInput(1, &input, sizeof(input)))
        return false;

    // Leave the key down long enough for an overlay that polls once per frame.
    Sleep(55);
    input.ki.dwFlags |= KEYEVENTF_KEYUP;
    SendInput(1, &input, sizeof(input));
    return true;
}

IDirect3DDevice CaptureDevice()
{
    winrt::com_ptr<ID3D11Device> d3d;
    winrt::check_hresult(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
        D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, d3d.put(), nullptr, nullptr));
    winrt::com_ptr<IInspectable> wrapper;
    winrt::check_hresult(CreateDirect3D11DeviceFromDXGIDevice(d3d.as<IDXGIDevice>().get(), wrapper.put()));
    return wrapper.as<IDirect3DDevice>();
}

InMemoryRandomAccessStream CaptureWindow(HWND window)
{
    if (!GraphicsCaptureSession::IsSupported())
        return nullptr;

    const auto factory = winrt::get_activation_factory<GraphicsCaptureItem, IGraphicsCaptureItemInterop>();
    GraphicsCaptureItem item{nullptr};
    winrt::check_hresult(factory->CreateForWindow(window, winrt::guid_of<GraphicsCaptureItem>(),
        winrt::put_abi(item)));
    const auto size = item.Size();
    if (size.Width <= 0 || size.Height <= 0)
        return nullptr;

    const auto pool = Direct3D11CaptureFramePool::CreateFreeThreaded(
        CaptureDevice(), DirectXPixelFormat::B8G8R8A8UIntNormalized, 1, size);
    const auto session = pool.CreateCaptureSession(item);
    if (const auto cursor = session.try_as<IGraphicsCaptureSession2>())
        cursor.IsCursorCaptureEnabled(false);
    session.StartCapture();

    Direct3D11CaptureFrame frame{nullptr};
    const auto timeout = GetTickCount64() + 1500;
    do {
        frame = pool.TryGetNextFrame();
        if (!frame)
            Sleep(10);
    } while (!frame && GetTickCount64() < timeout);
    if (!frame) {
        session.Close();
        pool.Close();
        return nullptr;
    }

    const auto content = frame.ContentSize();
    auto bitmap = SoftwareBitmap::CreateCopyFromSurfaceAsync(
        frame.Surface(), BitmapAlphaMode::Ignore).get();
    frame.Close();
    session.Close();
    pool.Close();

    const int width = std::min(content.Width, bitmap.PixelWidth());
    const int height = std::min(content.Height, bitmap.PixelHeight());
    if (width <= 0 || height <= 0)
        return nullptr;
    InMemoryRandomAccessStream bytes;
    const auto encoder = BitmapEncoder::CreateAsync(BitmapEncoder::PngEncoderId(), bytes).get();
    encoder.SetSoftwareBitmap(bitmap);
    if (width != bitmap.PixelWidth() || height != bitmap.PixelHeight())
        encoder.BitmapTransform().Bounds({0, 0, static_cast<uint32_t>(width), static_cast<uint32_t>(height)});
    encoder.FlushAsync().get();
    return bytes;
}

std::filesystem::path ScreenshotFolder()
{
    const std::filesystem::path custom{BridgeScreenshotDirectory()};
    if (custom.is_absolute()) {
        std::error_code error;
        std::filesystem::create_directories(custom, error);
        if (!error)
            return custom;
    }

    PWSTR pictures_path = nullptr;
    winrt::check_hresult(SHGetKnownFolderPath(FOLDERID_Pictures, 0, nullptr, &pictures_path));
    const std::unique_ptr<WCHAR, decltype(&CoTaskMemFree)> pictures_owner{pictures_path, CoTaskMemFree};
    const auto folder = std::filesystem::path(pictures_owner.get()) / L"SDL XInput Bridge";
    std::filesystem::create_directories(folder);
    return folder;
}

void SaveScreenshot(const InMemoryRandomAccessStream &bytes)
{
    WCHAR executable[MAX_PATH] = {};
    std::wstring name = L"Game";
    const DWORD length = GetModuleFileNameW(nullptr, executable, ARRAYSIZE(executable));
    if (length && length < ARRAYSIZE(executable)) {
        name.assign(executable, length);
        const auto slash = name.find_last_of(L"\\/");
        name.erase(0, slash == std::wstring::npos ? 0 : slash + 1);
        const auto extension = name.find_last_of(L'.');
        if (extension != std::wstring::npos)
            name.resize(extension);
    }

    SYSTEMTIME now;
    GetLocalTime(&now);
    WCHAR stamp[40];
    swprintf_s(stamp, L"-%04u%02u%02u-%02u%02u%02u-%03u", now.wYear, now.wMonth, now.wDay,
        now.wHour, now.wMinute, now.wSecond, now.wMilliseconds);

    const auto size = bytes.Size();
    if (!size || size > MAXDWORD)
        winrt::throw_hresult(E_FAIL);
    const auto length_in_bytes = static_cast<DWORD>(size);
    DataReader reader(bytes.GetInputStreamAt(0));
    if (reader.LoadAsync(length_in_bytes).get() != length_in_bytes)
        winrt::throw_hresult(HRESULT_FROM_WIN32(ERROR_HANDLE_EOF));
    std::vector<uint8_t> png(length_in_bytes);
    reader.ReadBytes(png);

    const std::wstring prefix = (ScreenshotFolder() / (name + stamp)).native();
    const std::wstring filename = prefix + L".png";
    GUID identifier;
    winrt::check_hresult(CoCreateGuid(&identifier));
    WCHAR suffix[40];
    if (!StringFromGUID2(identifier, suffix, ARRAYSIZE(suffix)))
        winrt::throw_hresult(E_FAIL);

    const std::wstring temporary = prefix + suffix + L".tmp";
    const HANDLE file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        winrt::throw_last_error();

    DWORD written = 0;
    const BOOL ok = WriteFile(file, png.data(), length_in_bytes, &written, nullptr);
    const DWORD write_error = ok ? ERROR_WRITE_FAULT : GetLastError();
    CloseHandle(file);
    if (!ok || written != length_in_bytes) {
        DeleteFileW(temporary.c_str());
        winrt::throw_hresult(HRESULT_FROM_WIN32(write_error));
    }
    if (!MoveFileExW(temporary.c_str(), filename.c_str(), MOVEFILE_WRITE_THROUGH)) {
        const DWORD error = GetLastError();
        if (error == ERROR_ALREADY_EXISTS || error == ERROR_FILE_EXISTS) {
            const std::wstring distinct = prefix + suffix + L".png";
            if (MoveFileExW(temporary.c_str(), distinct.c_str(), MOVEFILE_WRITE_THROUGH))
                return;
        }
        DeleteFileW(temporary.c_str());
        winrt::throw_hresult(HRESULT_FROM_WIN32(error));
    }
}

struct WindowJob {
    HWND window;
    HMODULE module;
};

WindowJob capture_job;
volatile LONG capture_in_progress;

DWORD WINAPI CaptureWorker(void *)
{
    const WindowJob job = capture_job;
    if (IsGameWindow(job.window) &&
        (SendSteamScreenshotHotkey(job.window) || (PreferSteamHotkey() && TriggerSteamScreenshot()))) {
        InterlockedExchange(&capture_in_progress, 0);
        FreeLibraryAndExitThread(job.module, 0);
    }
    try {
        winrt::init_apartment();
        try {
            if (IsGameWindow(job.window)) {
                if (const auto bytes = CaptureWindow(job.window))
                    SaveScreenshot(bytes);
            }
        } catch (...) {
            OutputDebugStringW(L"SDL XInput Bridge: screenshot capture failed.\n");
        }
        winrt::uninit_apartment();
    } catch (...) {
        OutputDebugStringW(L"SDL XInput Bridge: screenshot thread could not initialize.\n");
    }
    InterlockedExchange(&capture_in_progress, 0);
    FreeLibraryAndExitThread(job.module, 0);
}
} // namespace

extern "C" void RequestBridgeScreenshot(void)
{
    const HWND window = GetAncestor(GetForegroundWindow(), GA_ROOT);
    if (!bridge::desktop::IsGameWindow(window) || (!PreferSteamHotkey() && TriggerSteamScreenshot()))
        return;
    if (InterlockedCompareExchange(&capture_in_progress, 1, 0))
        return;

    HMODULE self = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
            reinterpret_cast<LPCWSTR>(&capture_job), &self)) {
        capture_job = {window, self};
        if (const HANDLE worker = CreateThread(nullptr, 0, CaptureWorker, nullptr, 0, nullptr)) {
            CloseHandle(worker);
            return;
        }
        FreeLibrary(self);
    }
    InterlockedExchange(&capture_in_progress, 0);
}
