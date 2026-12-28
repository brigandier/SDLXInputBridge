#define WIN32_LEAN_AND_MEAN
#define DIRECTINPUT_VERSION 0x0800
#include <windows.h>
#include <dinput.h>
#include <cwchar>
#include <intrin.h>
#include <new>
#include <type_traits>

using CreateInput = decltype(&DirectInput8Create);

static CreateInput LoadSystemInput()
{
    wchar_t path[MAX_PATH];
    const UINT length = GetSystemDirectoryW(path, ARRAYSIZE(path));
    if (!length || length >= ARRAYSIZE(path) ||
        wcscat_s(path, ARRAYSIZE(path), L"\\dinput8.dll"))
        return nullptr;
    HMODULE system = LoadLibraryExW(path, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    return system ? reinterpret_cast<CreateInput>(GetProcAddress(system, "DirectInput8Create")) : nullptr;
}

static bool IsTeamSonicRacing()
{
    wchar_t path[MAX_PATH];
    DWORD length = GetModuleFileNameW(nullptr, path, ARRAYSIZE(path));
    const wchar_t *name = length && length < ARRAYSIZE(path) ? wcsrchr(path, L'\\') : nullptr;
    return name && _wcsicmp(name + 1, L"GameApp_PcDx11_x64Final.exe") == 0;
}

static bool IsGameController(DWORD type)
{
    switch (GET_DIDEVICE_TYPE(type)) {
    case DI8DEVTYPE_JOYSTICK:
    case DI8DEVTYPE_GAMEPAD:
    case DI8DEVTYPE_DRIVING:
    case DI8DEVTYPE_FLIGHT:
    case DI8DEVTYPE_1STPERSON:
    case DI8DEVTYPE_SUPPLEMENTAL:
        return true;
    default:
        return false;
    }
}


using QuerySlots = DWORD (WINAPI *)(USHORT, USHORT);

// Match at most one DirectInput instance per confirmed SDL player in this enumeration.
struct Claims {
    DWORD taken = 0;

    bool Match(DWORD type, const GUID &product, QuerySlots query)
    {
        USHORT vendor = LOWORD(product.Data1), model = HIWORD(product.Data1);
        if (!IsGameController(type) || !vendor || !model || !query || taken == 15)
            return false;
        DWORD available = query(vendor, model) & 0x0fu & ~taken;
        if (!available) return false;
        taken |= available & (0u - available);
        return true;
    }
};

static bool UseBridge(DWORD type, const GUID &product, Claims &claims)
{
    static thread_local bool checking;
    if (checking || !IsGameController(type)) return false;
    HMODULE bridge = GetModuleHandleW(L"xinput1_3.dll");
    QuerySlots query = bridge ? reinterpret_cast<QuerySlots>(GetProcAddress(bridge,"TsrControllerSlots")) : nullptr;
    checking = true;
    bool claimed = claims.Match(type,product,query);
    checking = false;
    return claimed;
}

template <typename Interface, typename Char, typename Instance, typename Callback, typename SemanticsCallback, typename Config>
class InputFilter final : public Interface
{
    Interface *original;
    const IID &interface_id;
    LONG references = 1;

    using Device = std::conditional_t<sizeof(Char) == sizeof(wchar_t), IDirectInputDevice8W, IDirectInputDevice8A>;
    using Action = std::conditional_t<sizeof(Char) == sizeof(wchar_t), DIACTIONFORMATW, DIACTIONFORMATA>;
    struct Enumeration { Callback callback; void *context; Claims claims; };
    static BOOL CALLBACK FilterDevice(const Instance *device, void *context)
    {
        auto *enumeration = static_cast<Enumeration *>(context);
        if (IsGameController(device->dwDevType)) {
            if (UseBridge(device->dwDevType,device->guidProduct, enumeration->claims)) return DIENUM_CONTINUE;
        }
        return enumeration->callback(device, enumeration->context);
    }

    struct Semantics { SemanticsCallback callback; void *context; Claims claims; };
    static BOOL CALLBACK FilterSemantics(const Instance *instance, Device *device, DWORD flags,
                                         DWORD remaining, void *context)
    {
        auto *enumeration = static_cast<Semantics *>(context);
        if (IsGameController(instance->dwDevType)) {
            if (UseBridge(instance->dwDevType,instance->guidProduct, enumeration->claims)) return DIENUM_CONTINUE;
        }
        return enumeration->callback(instance, device, flags, remaining, enumeration->context);
    }

public:
    InputFilter(Interface *input, const IID &id) : original(input), interface_id(id) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **out) override
    {
        if (!out) return E_POINTER;
        if (IsEqualIID(id, IID_IUnknown) || IsEqualIID(id, interface_id)) {
            *out = static_cast<Interface *>(this);
            AddRef();
            return S_OK;
        }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&references); }
    ULONG STDMETHODCALLTYPE Release() override
    {
        const ULONG count = InterlockedDecrement(&references);
        if (!count) {
            original->Release();
            delete this;
        }
        return count;
    }
    HRESULT STDMETHODCALLTYPE CreateDevice(REFGUID id, Device **out, IUnknown *outer) override
    {
        return original->CreateDevice(id, out, outer);
    }
    HRESULT STDMETHODCALLTYPE EnumDevices(DWORD type, Callback callback, void *context, DWORD flags) override
    {
        if (!callback || type == DI8DEVCLASS_KEYBOARD || type == DI8DEVCLASS_POINTER)
            return original->EnumDevices(type, callback, context, flags);
        Enumeration enumeration{callback, context};
        return original->EnumDevices(type, FilterDevice, &enumeration, flags);
    }
    HRESULT STDMETHODCALLTYPE GetDeviceStatus(REFGUID id) override { return original->GetDeviceStatus(id); }
    HRESULT STDMETHODCALLTYPE RunControlPanel(HWND window, DWORD flags) override { return original->RunControlPanel(window, flags); }
    HRESULT STDMETHODCALLTYPE Initialize(HINSTANCE instance, DWORD version) override { return original->Initialize(instance, version); }
    HRESULT STDMETHODCALLTYPE FindDevice(REFGUID type, const Char *name, GUID *out) override
    { return original->FindDevice(type, name, out); }
    HRESULT STDMETHODCALLTYPE EnumDevicesBySemantics(const Char *name, Action *action, SemanticsCallback callback,
                                                       void *context, DWORD flags) override
    {
        if (!callback) return original->EnumDevicesBySemantics(name, action, callback, context, flags);
        Semantics enumeration{callback, context};
        return original->EnumDevicesBySemantics(name, action, FilterSemantics, &enumeration, flags);
    }
    HRESULT STDMETHODCALLTYPE ConfigureDevices(LPDICONFIGUREDEVICESCALLBACK callback, Config *params,
                                               DWORD flags, void *context) override
    { return original->ConfigureDevices(callback, params, flags, context); }
};

extern "C" HRESULT WINAPI DirectInput8Create(HINSTANCE instance, DWORD version, REFIID id, void **out, IUnknown *outer)
{
    static auto create = LoadSystemInput();
    if (!create) return DIERR_GENERIC;
    const HRESULT result = create(instance, version, id, out, outer);
    if (FAILED(result) || !out || !*out || outer || !IsTeamSonicRacing()) return result;
    HMODULE caller = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            static_cast<LPCWSTR>(_ReturnAddress()), &caller))
        return result;
    if (caller != GetModuleHandleW(nullptr)) {
        wchar_t module[MAX_PATH];
        DWORD length = GetModuleFileNameW(caller, module, ARRAYSIZE(module));
        if (!length || length >= ARRAYSIZE(module)) return result;
        const wchar_t *name = wcsrchr(module, L'\\');
        if (!name || _wcsicmp(name + 1, L"gameoverlayrenderer64.dll") != 0)
            return result;
    }
    if (IsEqualIID(id, IID_IDirectInput8W)) {
        using Filter = InputFilter<IDirectInput8W, wchar_t, DIDEVICEINSTANCEW, LPDIENUMDEVICESCALLBACKW,
                                   LPDIENUMDEVICESBYSEMANTICSCBW, DICONFIGUREDEVICESPARAMSW>;
        if (auto *filter = new (std::nothrow) Filter(static_cast<IDirectInput8W *>(*out), IID_IDirectInput8W))
            *out = filter;
    } else if (IsEqualIID(id, IID_IDirectInput8A)) {
        using Filter = InputFilter<IDirectInput8A, char, DIDEVICEINSTANCEA, LPDIENUMDEVICESCALLBACKA,
                                   LPDIENUMDEVICESBYSEMANTICSCBA, DICONFIGUREDEVICESPARAMSA>;
        if (auto *filter = new (std::nothrow) Filter(static_cast<IDirectInput8A *>(*out), IID_IDirectInput8A))
            *out = filter;
    }
    return result;
}
