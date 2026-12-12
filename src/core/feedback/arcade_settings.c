#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include "arcade_settings.h"

static unsigned int Percent(const wchar_t *text, unsigned int fallback)
{
    if (!*text)
        return fallback;
    unsigned int value = 0;
    for (; *text; ++text) {
        if (*text < L'0' || *text > L'9')
            return fallback;
        value = value * 10 + (*text - L'0');
        if (value > 25)
            return fallback;
    }
    return value;
}

static bool Value(const wchar_t *path, const wchar_t *section, const wchar_t *key,
    wchar_t *text, DWORD capacity)
{
    const DWORD length = GetPrivateProfileStringW(section, key, L"", text, capacity, path);
    return length && length < capacity - 1;
}

static void ReadSection(const wchar_t *path, const wchar_t *section,
    struct ArcadeTriggerConfig *config, bool profile_default)
{
    wchar_t value[32];
    if (Value(path, section, L"TriggerFeedback", value, ARRAYSIZE(value))) {
        if (lstrcmpiW(value, L"off") == 0)
            config->enabled = false;
        else if (lstrcmpiW(value, L"on") == 0)
            config->enabled = true;
        else if (lstrcmpiW(value, L"auto") == 0)
            config->enabled = profile_default;
    }
    if (Value(path, section, L"LeftTriggerPercent", value, ARRAYSIZE(value)))
        config->left_percent = Percent(value, config->left_percent);
    if (Value(path, section, L"RightTriggerPercent", value, ARRAYSIZE(value)))
        config->right_percent = Percent(value, config->right_percent);
}

struct ArcadeTriggerConfig ReadArcadeTriggerConfig(const wchar_t *path,
    const wchar_t *profile, const wchar_t *family, unsigned int vendor,
    unsigned int product, bool profile_default)
{
    struct ArcadeTriggerConfig config = ArcadeTriggerDefaults();
    config.enabled = profile_default;
    if (!path || !*path || vendor > 65535 || product > 65535 ||
        (profile && wcslen(profile) > 48) || (family && wcslen(family) > 48))
        return config;
    const wchar_t *bases[2] = {L"general", profile};
    for (unsigned int i = 0; i < 2 && bases[i] && *bases[i]; ++i) {
        ReadSection(path, bases[i], &config, profile_default);
        wchar_t section[128];
        if (family && *family && swprintf_s(section, ARRAYSIZE(section),
            L"%ls.%ls", bases[i], family) >= 0)
            ReadSection(path, section, &config, profile_default);
        if ((vendor || product) && swprintf_s(section, ARRAYSIZE(section),
            L"%ls.%04x-%04x", bases[i], vendor, product) >= 0)
            ReadSection(path, section, &config, profile_default);
    }
    return config;
}
