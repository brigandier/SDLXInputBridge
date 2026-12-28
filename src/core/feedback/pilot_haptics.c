#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include "pilot_haptics.h"
#include "core/settings.h"
#include <SDL3/SDL_joystick.h>
#include <audioclient.h>
#include <hidsdi.h>
#include <mmdeviceapi.h>
#include <setupapi.h>
#include <ks.h>
#include <ksmedia.h>

#include "pilot_wave.h"
#include "pilot_bluetooth.h"
#include "bluetooth_recovery.h"

#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

enum { OPENING, READY, FAILED };

struct PilotWorker {
    volatile LONG references, status, request, last_poll, output_owned, bluetooth_session;
    HANDLE stop;
    unsigned int index;
    float event_gain;
    uint16_t model;
    bool bluetooth;
    WCHAR path[512];
};

static struct PilotSlot {
    struct PilotWorker *worker;
    LONG last_status, last_session;
    bool tried;
} slots[4];

// The bridge serializes slot operations. Workers only see their own generation.
static bool pilot_enabled;
static float pilot_low_gain = 1.0f;
static PilotCueReader pilot_cue_reader;
static PilotCueReader pilot_boost_reader;
static PilotCueReader pilot_drift_reader;
static PilotCueReader pilot_navigation_reader;
static PilotCueReader pilot_pickup_reader;

static const DEVPROPKEY container_property = {
    {0x8c7ed206, 0x3f8a, 0x4827, {0xb3, 0xab, 0xae, 0x9e, 0x1f, 0xae, 0xfc, 0x6c}}, 2
};
static const GUID pcm_guid = {1, 0, 0x0010, {0x80, 0, 0, 0xaa, 0, 0x38, 0x9b, 0x71}};
static const GUID float_guid = {3, 0, 0x0010, {0x80, 0, 0, 0xaa, 0, 0x38, 0x9b, 0x71}};
static const CLSID mmdevapi_class = {0xbcde0395, 0xe52f, 0x467c, {0x8e, 0x3d, 0xc4, 0x57, 0x92, 0x91, 0x69, 0x2e}};
static const IID endpoint_enumerator_iid = {0xa95664d2, 0x9614, 0x4f35, {0xa7, 0x46, 0xde, 0x8d, 0xb6, 0x36, 0x17, 0xe6}};
static const IID audio_client_iid = {0x1cb9ad4c, 0xdbfa, 0x4c32, {0xb1, 0x78, 0xc2, 0xf5, 0x68, 0xa7, 0x03, 0xb2}};
static const IID renderer_iid = {0xf294acfc, 0x3146, 0x4483, {0xa7, 0xbf, 0xad, 0xdc, 0xa7, 0xc2, 0x60, 0xe2}};

static bool DeviceContainer(const WCHAR *path, GUID *container)
{
    HDEVINFO list = SetupDiCreateDeviceInfoList(NULL, NULL);
    if (list == INVALID_HANDLE_VALUE)
        return false;
    SP_DEVICE_INTERFACE_DATA device_interface = {sizeof(device_interface)};
    SP_DEVINFO_DATA device = {sizeof(device)};
    DWORD bytes = 0;
    bool found = false;
    if (SetupDiOpenDeviceInterfaceW(list, path, 0, &device_interface)) {
        SetupDiGetDeviceInterfaceDetailW(list, &device_interface, NULL, 0, &bytes, NULL);
        if (bytes >= sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W) && bytes <= 8192) {
            SP_DEVICE_INTERFACE_DETAIL_DATA_W *detail = HeapAlloc(GetProcessHeap(), 0, bytes);
            if (detail) {
                detail->cbSize = sizeof(*detail);
                DEVPROPTYPE type;
                found = SetupDiGetDeviceInterfaceDetailW(list, &device_interface, detail, bytes, NULL, &device) &&
                    SetupDiGetDevicePropertyW(list, &device, &container_property, &type,
                        (BYTE *)container, sizeof(*container), &bytes, 0) &&
                    type == DEVPROP_TYPE_GUID && bytes == sizeof(*container) && !IsEqualGUID(container, &GUID_NULL);
                HeapFree(GetProcessHeap(), 0, detail);
            }
        }
    }
    SetupDiDestroyDeviceInfoList(list);
    return found;
}

static bool EndpointMatches(IMMDevice *device, const GUID *expected)
{
    IPropertyStore *properties;
    if (FAILED(IMMDevice_OpenPropertyStore(device, STGM_READ, &properties)))
        return false;
    PROPERTYKEY key = {container_property.fmtid, container_property.pid};
    PROPVARIANT value = {0};
    bool matches = false;
    if (SUCCEEDED(IPropertyStore_GetValue(properties, &key, &value))) {
        if (value.vt == VT_CLSID && value.puuid) {
            matches = IsEqualGUID(value.puuid, expected) != 0;
        } else if (value.vt == VT_LPWSTR && value.pwszVal) {
            GUID decoded;
            matches = SUCCEEDED(CLSIDFromString(value.pwszVal, &decoded)) && IsEqualGUID(&decoded, expected);
        }
    }
    PropVariantClear(&value);
    IPropertyStore_Release(properties);
    return matches;
}

static HRESULT FindRenderEndpoint(const GUID *container, IMMDevice **endpoint)
{
    IMMDeviceEnumerator *enumerator;
    HRESULT hr = CoCreateInstance(&mmdevapi_class, NULL, CLSCTX_INPROC_SERVER,
        &endpoint_enumerator_iid, (void **)&enumerator);
    if (FAILED(hr))
        return hr;
    IMMDeviceCollection *collection = NULL;
    hr = IMMDeviceEnumerator_EnumAudioEndpoints(enumerator, eRender, DEVICE_STATE_ACTIVE, &collection);
    UINT count = 0;
    if (SUCCEEDED(hr))
        hr = IMMDeviceCollection_GetCount(collection, &count);
    if (SUCCEEDED(hr)) {
        hr = HRESULT_FROM_WIN32(ERROR_NOT_FOUND);
        for (UINT i = 0; i < count; ++i) {
            IMMDevice *candidate;
            if (FAILED(IMMDeviceCollection_Item(collection, i, &candidate)))
                continue;
            if (!EndpointMatches(candidate, container)) {
                IMMDevice_Release(candidate);
                continue;
            }
            if (*endpoint) {
                IMMDevice_Release(candidate);
                IMMDevice_Release(*endpoint);
                *endpoint = NULL;
                hr = HRESULT_FROM_WIN32(ERROR_DUP_NAME);
                break;
            }
            *endpoint = candidate;
            hr = S_OK;
        }
    }
    if (collection)
        IMMDeviceCollection_Release(collection);
    IMMDeviceEnumerator_Release(enumerator);
    return hr;
}

static bool QuadFormat(const WAVEFORMATEX *format)
{
    if (format->nChannels != 4 || format->nSamplesPerSec < 32000 || format->nSamplesPerSec > 96000 ||
        format->wFormatTag != WAVE_FORMAT_EXTENSIBLE ||
        format->cbSize < sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX) ||
        format->nBlockAlign != format->wBitsPerSample / 2)
        return false;
    const WAVEFORMATEXTENSIBLE *quad = (const WAVEFORMATEXTENSIBLE *)format;
    if (quad->dwChannelMask != 0 && quad->dwChannelMask != KSAUDIO_SPEAKER_QUAD)
        return false;
    return (format->wBitsPerSample == 16 && IsEqualGUID(&quad->SubFormat, &pcm_guid)) ||
        (format->wBitsPerSample == 32 && IsEqualGUID(&quad->SubFormat, &float_guid));
}

static HRESULT OpenRender(const WCHAR *path, IAudioClient **client, WAVEFORMATEX **format)
{
    GUID container;
    if (!DeviceContainer(path, &container))
        return HRESULT_FROM_WIN32(ERROR_NOT_FOUND);
    IMMDevice *endpoint = NULL;
    HRESULT hr = FindRenderEndpoint(&container, &endpoint);
    if (FAILED(hr))
        return hr;
    hr = IMMDevice_Activate(endpoint, &audio_client_iid, CLSCTX_INPROC_SERVER, NULL, (void **)client);
    IMMDevice_Release(endpoint);
    if (FAILED(hr))
        return hr;
    hr = IAudioClient_GetMixFormat(*client, format);
    if (FAILED(hr))
        return hr;
    if (!QuadFormat(*format))
        return AUDCLNT_E_UNSUPPORTED_FORMAT;
    return IAudioClient_Initialize(*client, AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_NOPERSIST,
        200000, 0, *format, NULL);
}

static bool MayRender(struct PilotWorker *worker, DWORD now)
{
    DWORD owner = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &owner);
    const DWORD last_poll = (DWORD)InterlockedCompareExchange(&worker->last_poll, 0, 0);
    return owner == GetCurrentProcessId() && now - last_poll <= 100 &&
        InterlockedCompareExchange(&worker->output_owned, 0, 0) != 0;
}

static void FillFrames(BYTE *buffer, UINT frames, const WAVEFORMATEX *format,
    struct PilotWave *wave, DWORD request, float cue, float boost, float navigation, float drift)
{
    const unsigned int rate = format->nSamplesPerSec;
    for (UINT i = 0; i < frames; ++i) {
        float sample[4];
        PilotWaveFrame(wave, rate, LOWORD(request), HIWORD(request), pilot_low_gain, cue, sample);
        PilotBoostFrame(wave, rate, boost, sample);
        PilotNavigationFrame(wave, rate, navigation, sample);
        PilotDriftFrame(wave, rate, drift, sample);
        for (unsigned int motor = 2; motor < 4; ++motor)
            sample[motor] = fminf(1.f, fmaxf(-1.f, sample[motor]));
        if (format->wBitsPerSample == 32) {
            memcpy(buffer, sample, sizeof(sample));
        } else {
            for (unsigned int channel = 0; channel < 4; ++channel)
                ((int16_t *)buffer)[channel] = (int16_t)(sample[channel] * 32767.0f);
        }
        buffer += format->nBlockAlign;
    }
}

static HRESULT RunRender(struct PilotWorker *worker, IAudioClient *client, const WAVEFORMATEX *format)
{
    IAudioRenderClient *render = NULL;
    UINT32 capacity;
    HRESULT hr = IAudioClient_GetBufferSize(client, &capacity);
    if (SUCCEEDED(hr))
        hr = IAudioClient_GetService(client, &renderer_iid, (void **)&render);
    if (SUCCEEDED(hr))
        hr = IAudioClient_Start(client);
    if (SUCCEEDED(hr)) {
        struct PilotWave wave = {0};
        InterlockedExchange(&worker->status, READY);
        while (WaitForSingleObject(worker->stop, 4) == WAIT_TIMEOUT) {
            UINT32 used;
            hr = IAudioClient_GetCurrentPadding(client, &used);
            if (FAILED(hr))
                break;
            const UINT32 target = min(capacity, format->nSamplesPerSec / 50);
            if (used >= target)
                continue;
            const UINT32 frames = target - used;
            BYTE *output;
            hr = IAudioRenderClient_GetBuffer(render, frames, &output);
            if (FAILED(hr))
                break;
            const DWORD now = GetTickCount();
            DWORD request = 0;
            float cue = 0, boost = 0, navigation = 0, pickup = 0, drift = 0;
            const bool render_enabled = MayRender(worker, now);
            if (!render_enabled)
                wave = (struct PilotWave){0};
            if (render_enabled) {
                request = (DWORD)InterlockedCompareExchange(&worker->request, 0, 0);
                if (pilot_cue_reader)
                    cue = worker->event_gain * pilot_cue_reader(worker->index, now);
                if (pilot_boost_reader)
                    boost = worker->event_gain * pilot_boost_reader(worker->index, now);
                if (pilot_drift_reader)
                    drift = worker->event_gain * pilot_drift_reader(worker->index, now);
                if (pilot_navigation_reader)
                    navigation = worker->event_gain * pilot_navigation_reader(worker->index, now);
                if (pilot_pickup_reader)
                    pickup = worker->event_gain * pilot_pickup_reader(worker->index, now);
            }
            FillFrames(output, frames, format, &wave, request, cue, boost, fmaxf(navigation, pickup), drift);
            hr = IAudioRenderClient_ReleaseBuffer(render, frames, 0);
            if (FAILED(hr))
                break;
        }
        IAudioClient_Stop(client);
    }
    if (render)
        IAudioRenderClient_Release(render);
    return hr;
}

static USHORT BluetoothOutputSize(HANDLE device, uint16_t model)
{
    HIDD_ATTRIBUTES attributes = {sizeof(attributes)};
    PHIDP_PREPARSED_DATA descriptor;
    if (!HidD_GetAttributes(device, &attributes) ||
        attributes.VendorID != 0x054c || attributes.ProductID != model ||
        !HidD_GetPreparsedData(device, &descriptor))
        return 0;
    HIDP_CAPS capabilities;
    const NTSTATUS status = HidP_GetCaps(descriptor, &capabilities);
    HidD_FreePreparsedData(descriptor);
    if (status != HIDP_STATUS_SUCCESS || capabilities.UsagePage != 1 || capabilities.Usage != 5 ||
        capabilities.OutputReportByteLength < BluetoothHapticReportLength ||
        capabilities.OutputReportByteLength > 1024)
        return 0;
    return capabilities.OutputReportByteLength;
}

static HRESULT WriteBluetooth(HANDLE device, HANDLE done, HANDLE stop, BYTE *report, DWORD length)
{
    OVERLAPPED write = {0};
    DWORD sent;
    write.hEvent = done;
    ResetEvent(done);
    if (!WriteFile(device, report, length, &sent, &write)) {
        const DWORD error = GetLastError();
        if (error != ERROR_IO_PENDING)
            return HRESULT_FROM_WIN32(error);
        HANDLE events[] = {done, stop};
        const DWORD waited = WaitForMultipleObjects(ARRAYSIZE(events), events, FALSE, 35);
        if (waited != WAIT_OBJECT_0) {
            DWORD cause = ERROR_OPERATION_ABORTED;
            if (waited == WAIT_TIMEOUT)
                cause = ERROR_TIMEOUT;
            else if (waited == WAIT_FAILED)
                cause = GetLastError();
            CancelIoEx(device, &write);
            // A write may have completed just before the timeout. Always drain it
            // before releasing the report buffer and its OVERLAPPED structure.
            const BOOL completed = GetOverlappedResult(device, &write, &sent, TRUE);
            if (waited != WAIT_TIMEOUT || !completed)
                return HRESULT_FROM_WIN32(cause);
        } else if (!GetOverlappedResult(device, &write, &sent, FALSE)) {
            return HRESULT_FROM_WIN32(GetLastError());
        }
    }
    return sent == length ? S_OK : HRESULT_FROM_WIN32(ERROR_WRITE_FAULT);
}

static HRESULT RunBluetooth(struct PilotWorker *worker, ULONGLONG *ready_since)
{
    HANDLE device = CreateFileW(worker->path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
    if (device == INVALID_HANDLE_VALUE)
        return HRESULT_FROM_WIN32(GetLastError());
    DWORD length = BluetoothOutputSize(device, worker->model);
    if (!length) {
        CloseHandle(device);
        return HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED);
    }

    HANDLE done = CreateEventW(NULL, TRUE, FALSE, NULL);
    HANDLE timer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
        TIMER_MODIFY_STATE | SYNCHRONIZE);
    if (!timer)
        timer = CreateWaitableTimerW(NULL, FALSE, NULL);
    HRESULT hr = E_FAIL;
    LARGE_INTEGER frequency, current;
    if (done && timer && QueryPerformanceFrequency(&frequency) && QueryPerformanceCounter(&current)) {
        struct BluetoothHapticSequence sequence = {0};
        BYTE report[1024] = {0}; // Windows requires the collection's padded output length.
        int8_t samples[BluetoothHapticFrames * 2] = {0};
        struct PilotWave wave = {0};
        bool was_active = false;
        BluetoothHapticReport(report, &sequence, samples);
        hr = WriteBluetooth(device, done, worker->stop, report, length);
        if (SUCCEEDED(hr)) {
            *ready_since = GetTickCount64();
            InterlockedIncrement(&worker->bluetooth_session);
            InterlockedExchange(&worker->status, READY);
            const LONGLONG interval = frequency.QuadPart * BluetoothHapticFrames / BluetoothHapticRate;
            LONGLONG next = current.QuadPart + interval;
            HANDLE events[] = {worker->stop, timer};
            while (WaitForSingleObject(worker->stop, 0) == WAIT_TIMEOUT) {
                QueryPerformanceCounter(&current);
                if (next < current.QuadPart)
                    next = current.QuadPart; // Drop overdue frames rather than queueing old effects.
                LARGE_INTEGER wait;
                wait.QuadPart = -1 - (next - current.QuadPart) * 10000000 / frequency.QuadPart;
                if (!SetWaitableTimer(timer, &wait, 0, NULL, NULL, FALSE)) {
                    hr = HRESULT_FROM_WIN32(GetLastError());
                    break;
                }
                const DWORD waited = WaitForMultipleObjects(ARRAYSIZE(events), events, FALSE, INFINITE);
                if (waited != WAIT_OBJECT_0 + 1) {
                    if (waited == WAIT_FAILED)
                        hr = HRESULT_FROM_WIN32(GetLastError());
                    break;
                }
                next += interval;
                const DWORD now = GetTickCount();
                const bool render = MayRender(worker, now);
                const DWORD request = render ? (DWORD)InterlockedCompareExchange(&worker->request, 0, 0) : 0;
                const float cue = render && pilot_cue_reader ? worker->event_gain * pilot_cue_reader(worker->index, now) : 0;
                const float boost = render && pilot_boost_reader ? worker->event_gain * pilot_boost_reader(worker->index, now) : 0;
                const float drift = render && pilot_drift_reader ? worker->event_gain * pilot_drift_reader(worker->index, now) : 0;
                const float navigation = render && pilot_navigation_reader
                    ? worker->event_gain * pilot_navigation_reader(worker->index, now) : 0;
                const float pickup = render && pilot_pickup_reader ? worker->event_gain * pilot_pickup_reader(worker->index, now) : 0;
                const float tap = fmaxf(navigation, pickup);
                if (!render)
                    wave = (struct PilotWave){0};
                const bool active = request || boost > 0 || wave.boost_envelope > 0.005f ||
                    tap > 0 || wave.navigation_envelope > 0.005f ||
                    drift > 0 || cue > 0 || wave.cue > 0.005f ||
                    wave.envelope[0] > 0.005f || wave.envelope[1] > 0.005f;
                if (active || was_active) {
                    for (unsigned int i = 0; i < BluetoothHapticFrames; ++i) {
                        float sample[4] = {0};
                        if (active) {
                            PilotWaveFrame(&wave, BluetoothHapticRate, LOWORD(request), HIWORD(request),
                                pilot_low_gain, cue, sample);
                            PilotBoostFrame(&wave, BluetoothHapticRate, boost, sample);
                            PilotNavigationFrame(&wave, BluetoothHapticRate, tap, sample);
                        PilotDriftFrame(&wave, BluetoothHapticRate, drift, sample);
                        }
                        samples[i * 2] = BluetoothHapticSample(sample[2]);
                        samples[i * 2 + 1] = BluetoothHapticSample(sample[3]);
                    }
                    BluetoothHapticReport(report, &sequence, samples);
                    hr = WriteBluetooth(device, done, worker->stop, report, length);
                    if (FAILED(hr))
                        break;
                }
                was_active = active;
            }
        }
    }
    if (timer)
        CloseHandle(timer);
    if (done)
        CloseHandle(done);
    CloseHandle(device);
    return hr;
}

static void FreeWorker(struct PilotWorker *worker)
{
    if (InterlockedDecrement(&worker->references) == 0) {
        CloseHandle(worker->stop);
        HeapFree(GetProcessHeap(), 0, worker);
    }
}

static void RunBluetoothWithRecovery(struct PilotWorker *worker)
{
    unsigned int retries = 0;
    while (WaitForSingleObject(worker->stop, 0) == WAIT_TIMEOUT) {
        ULONGLONG ready_since = 0;
        const HRESULT result = RunBluetooth(worker, &ready_since);
        InterlockedExchange(&worker->status, FAILED);
        InterlockedExchange(&worker->output_owned, 0);
        InterlockedExchange(&worker->request, 0);
        if (SUCCEEDED(result) || WaitForSingleObject(worker->stop, 0) != WAIT_TIMEOUT)
            break;

        const ULONGLONG ready_duration = ready_since ? GetTickCount64() - ready_since : 0;
        const DWORD delay = BluetoothRetryDelay(result, &retries, ready_duration);
        if (!delay || WaitForSingleObject(worker->stop, delay) != WAIT_TIMEOUT)
            break;
    }
}

static DWORD WINAPI PilotThread(void *context)
{
    struct PilotWorker *worker = context;
    if (worker->bluetooth) {
        RunBluetoothWithRecovery(worker);
        InterlockedExchange(&worker->status, FAILED);
        FreeWorker(worker);
        return 0;
    }
    IAudioClient *client = NULL;
    WAVEFORMATEX *format = NULL;
    HRESULT hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (SUCCEEDED(hr)) {
        hr = OpenRender(worker->path, &client, &format);
        if (SUCCEEDED(hr) && WaitForSingleObject(worker->stop, 0) == WAIT_TIMEOUT) {
            hr = RunRender(worker, client, format);
        }
        if (client)
            IAudioClient_Release(client);
        CoTaskMemFree(format);
        CoUninitialize();
    }
    InterlockedExchange(&worker->status, FAILED);
    FreeWorker(worker);
    return 0;
}

void EnablePilotHaptics(unsigned int low_percent)
{
    if (pilot_enabled)
        return;
    HMODULE module;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
            (const WCHAR *)&pilot_enabled, &module))
        return;
    if (low_percent <= 120)
        pilot_low_gain = low_percent / 100.0f;
    pilot_enabled = true;
}

void SetPilotCueReader(PilotCueReader reader)
{
    pilot_cue_reader = reader;
}

void SetPilotBoostReader(PilotCueReader reader)
{
    pilot_boost_reader = reader;
}

void SetPilotDriftReader(PilotCueReader reader)
{
    pilot_drift_reader = reader;
}

void SetPilotNavigationReader(PilotCueReader reader)
{
    pilot_navigation_reader = reader;
}

void SetPilotPickupReader(PilotCueReader reader)
{
    pilot_pickup_reader = reader;
}

bool UpdatePilotHaptics(unsigned int index, ULONGLONG now)
{
    if (!pilot_enabled || index >= ARRAYSIZE(slots))
        return false;
    struct PilotSlot *slot = &slots[index];
    if (!slot->worker)
        return false;
    InterlockedExchange(&slot->worker->last_poll, (LONG)now);
    const LONG status = InterlockedCompareExchange(&slot->worker->status, 0, 0);
    const LONG session = InterlockedCompareExchange(&slot->worker->bluetooth_session, 0, 0);
    // A reopen can complete between game polls without the game observing FAILED.
    if (status == slot->last_status && session == slot->last_session)
        return false;
    slot->last_status = status;
    slot->last_session = session;
    return true;
}

void PrimePilotHaptics(SDL_Gamepad *pad, unsigned int index)
{
    if (!pilot_enabled || index >= ARRAYSIZE(slots) || !pad || !BridgeRumblePercent(index))
        return;
    if (SDL_GetGamepadSteamHandle(pad) || SDL_GetRealGamepadType(pad) != SDL_GAMEPAD_TYPE_PS5 ||
        SDL_GetJoystickGUID(SDL_GetGamepadJoystick(pad)).data[14] != 'h')
        return;
    struct PilotSlot *slot = &slots[index];
    if (!slot->tried) {
        slot->tried = true;
        const uint16_t model = SDL_GetGamepadProduct(pad);
        if (SDL_GetGamepadVendor(pad) == 0x054c && (model == 0x0ce6 || model == 0x0df2)) {
            const char *path = SDL_GetGamepadPath(pad);
            struct PilotWorker *worker = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*worker));
            if (worker && path && MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1,
                    worker->path, ARRAYSIZE(worker->path)) && (worker->stop = CreateEventW(NULL, TRUE, FALSE, NULL))) {
                worker->references = 2;
                worker->index = index;
                worker->event_gain = min(100u, BridgeRumblePercent(index)) / 100.f;
                worker->model = model;
                const SDL_GUID guid = SDL_GetJoystickGUID(SDL_GetGamepadJoystick(pad));
                worker->bluetooth = PilotUsesBluetooth(guid.data);
                worker->last_poll = (LONG)GetTickCount();
                HANDLE thread = CreateThread(NULL, 0, PilotThread, worker, 0, NULL);
                if (thread) {
                    slot->worker = worker;
                    CloseHandle(thread);
                } else {
                    worker->references = 1;
                    FreeWorker(worker);
                }
            } else {
                if (worker)
                    HeapFree(GetProcessHeap(), 0, worker);
            }
        }
    }
}

bool SendPilotHaptics(SDL_Gamepad *pad, unsigned int index, WORD low, WORD high)
{
    if (!pilot_enabled || index >= ARRAYSIZE(slots) || !pad)
        return false;
    struct PilotSlot *slot = &slots[index];
    if (!slot->worker || InterlockedCompareExchange(&slot->worker->status, 0, 0) != READY)
        return false;
    if (!InterlockedCompareExchange(&slot->worker->output_owned, 0, 0)) {
        if (!SDL_RumbleGamepad(pad, 0, 0, 0)) {
            SetEvent(slot->worker->stop);
            return false;
        }
        InterlockedExchange(&slot->worker->output_owned, 1);
    }
    InterlockedExchange(&slot->worker->request, (LONG)MAKELONG(low, high));
    return true;
}

void ReleasePilotHaptics(unsigned int index)
{
    if (index >= ARRAYSIZE(slots))
        return;
    struct PilotSlot *slot = &slots[index];
    if (slot->worker) {
        InterlockedExchange(&slot->worker->output_owned, 0);
        InterlockedExchange(&slot->worker->request, 0);
        SetEvent(slot->worker->stop);
        FreeWorker(slot->worker);
    }
    *slot = (struct PilotSlot){0};
}
