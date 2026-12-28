#pragma once

#include <windows.h>

// Return zero for permanent failures and for an exhausted retry window.
static inline DWORD BluetoothRetryDelay(HRESULT result, unsigned int *retries,
    ULONGLONG ready_duration_ms)
{
    if (SUCCEEDED(result) || HRESULT_FACILITY(result) != FACILITY_WIN32)
        return 0;
    switch (HRESULT_CODE(result)) {
    case ERROR_OPERATION_ABORTED:
    case ERROR_TIMEOUT:
    case ERROR_DEVICE_NOT_CONNECTED:
    case ERROR_GEN_FAILURE:
    case ERROR_FILE_NOT_FOUND:
        break;
    default:
        return 0;
    }

    static const DWORD delay_ms[] = {250, 750, 1500};
    if (ready_duration_ms >= 10000)
        *retries = 0;
    if (*retries >= ARRAYSIZE(delay_ms))
        return 0;
    return delay_ms[(*retries)++];
}
