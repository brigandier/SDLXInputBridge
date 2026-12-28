#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>

enum {
    BluetoothHapticRate = 3000,
    BluetoothHapticFrames = 64,
    BluetoothHapticReportLength = 142,
    BluetoothHapticPayload = 10
};

struct BluetoothHapticSequence {
    uint8_t report;
    uint8_t audio;
};

static inline bool PilotUsesBluetooth(const uint8_t guid[16])
{
    // SDL 3.4.16 HIDAPI GUID: the first two bytes are the actual bus.
    // A USB receiver can mark its logical connection state as wireless.
    return guid[0] == 0x05 && guid[1] == 0 && guid[14] == 'h';
}

static inline uint32_t BluetoothHapticCrcStep(uint32_t crc, uint8_t byte)
{
    crc ^= byte;
    for (unsigned int bit = 0; bit < 8; ++bit)
        crc = (crc >> 1) ^ ((crc & 1) ? UINT32_C(0xedb88320) : 0);
    return crc;
}

static inline void BluetoothHapticReport(uint8_t *report, struct BluetoothHapticSequence *sequence,
    const int8_t samples[BluetoothHapticFrames * 2])
{
    memset(report, 0, BluetoothHapticReportLength);
    report[0] = 0x32; // Haptics-only Bluetooth output.
    report[1] = (uint8_t)(sequence->report++ << 4);
    report[2] = 0x91;
    report[3] = 4;
    report[4] = 0x66;
    report[5] = report[6] = 48; // The audio session's controller buffer.
    report[7] = sequence->audio;
    sequence->audio += 2;
    report[8] = 0xd2; // Two consecutive stereo frames.
    report[9] = 64; // Bytes per frame.
    memcpy(report + BluetoothHapticPayload, samples, BluetoothHapticFrames * 2);
    uint32_t crc = BluetoothHapticCrcStep(UINT32_MAX, 0xa2);
    for (unsigned int i = 0; i < BluetoothHapticReportLength - 4; ++i)
        crc = BluetoothHapticCrcStep(crc, report[i]);
    crc ^= UINT32_MAX;
    for (unsigned int i = 0; i < 4; ++i)
        report[BluetoothHapticReportLength - 4 + i] = (uint8_t)(crc >> (i * 8));
}

static inline int8_t BluetoothHapticSample(float sample)
{
    if (sample > 1.0f)
        sample = 1.0f;
    else if (sample < -1.0f)
        sample = -1.0f;
    return (int8_t)lroundf(sample * 127.0f);
}
