#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include <Xinput.h>
#include "settings.h"
#ifdef XINPUT_BRIDGE_TEAM_SONIC_RACING
#include "profiles/team_sonic_racing/rumble_defaults.h"
#endif
#include "controller_led.h"

#define LED_AUTOMATIC UINT32_MAX

struct PlayerSettings {
    uint32_t led;
    unsigned int rumble_percent;
};

static struct PlayerSettings players[XUSER_MAX_COUNT];
static int dualsense_boost = -1;
static wchar_t settings_path[1024];
static const wchar_t *profile_section;

static bool haptic_feedback;
static unsigned int haptic_low_percent = 100;
static bool screenshot_enabled = true;
static bool steam_overlay_enabled = true;
static wchar_t screenshot_directory[1024];

// Resolve the file relative to the bridge module, even when the game changes its working directory.
static bool SettingsPath(wchar_t *path, DWORD capacity)
{
    static const wchar_t filename[] = L"SDLXInputBridge.ini";
    HMODULE self;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            (LPCWSTR)&players, &self))
        return false;
    const DWORD length = GetModuleFileNameW(self, path, capacity);
    if (!length || length >= capacity)
        return false;
    wchar_t *name = wcsrchr(path, L'\\');
    if (!name || capacity - (name + 1 - path) < ARRAYSIZE(filename))
        return false;
    memcpy(name + 1, filename, sizeof(filename));
    const DWORD attrs = GetFileAttributesW(path);
    return attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY);
}

static const wchar_t *const button_keys[] = {
    [SDL_GAMEPAD_BUTTON_SOUTH] = L"A",
    [SDL_GAMEPAD_BUTTON_EAST] = L"B",
    [SDL_GAMEPAD_BUTTON_WEST] = L"X",
    [SDL_GAMEPAD_BUTTON_NORTH] = L"Y",
    [SDL_GAMEPAD_BUTTON_BACK] = L"Back",
    [SDL_GAMEPAD_BUTTON_GUIDE] = L"Guide",
    [SDL_GAMEPAD_BUTTON_START] = L"Start",
    [SDL_GAMEPAD_BUTTON_LEFT_STICK] = L"LS",
    [SDL_GAMEPAD_BUTTON_RIGHT_STICK] = L"RS",
    [SDL_GAMEPAD_BUTTON_LEFT_SHOULDER] = L"LB",
    [SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER] = L"RB",
    [SDL_GAMEPAD_BUTTON_DPAD_UP] = L"DpadUp",
    [SDL_GAMEPAD_BUTTON_DPAD_DOWN] = L"DpadDown",
    [SDL_GAMEPAD_BUTTON_DPAD_LEFT] = L"DpadLeft",
    [SDL_GAMEPAD_BUTTON_DPAD_RIGHT] = L"DpadRight"
};

static bool ReadValue(const wchar_t *path, const wchar_t *section, const wchar_t *key,
                      wchar_t *value, DWORD capacity)
{
    const DWORD length = GetPrivateProfileStringW(section, key, L"", value, capacity, path);
    return length && length < capacity - 1;
}

static unsigned int ParsePercent(const wchar_t *value, unsigned int fallback)
{
    unsigned int percent = 0;
    for (const wchar_t *digit = value; *digit; ++digit) {
        if (*digit < L'0' || *digit > L'9')
            return fallback;
        percent = percent * 10 + (*digit - L'0');
        if (percent > 200)
            return fallback;
    }
    return percent;
}

static int HexDigit(wchar_t digit)
{
    if (digit >= L'0' && digit <= L'9')
        return digit - L'0';
    if (digit >= L'A' && digit <= L'F')
        return digit - L'A' + 10;
    if (digit >= L'a' && digit <= L'f')
        return digit - L'a' + 10;
    return -1;
}

static uint32_t ParseLed(const wchar_t *value, uint32_t fallback)
{
    if (lstrcmpiW(value, L"auto") == 0)
        return LED_AUTOMATIC;
    if (lstrcmpiW(value, L"off") == 0)
        return 0;
    if (value[0] != L'#' || wcslen(value) != 7)
        return fallback;
    uint32_t rgb = 0;
    for (const wchar_t *digit = value + 1; *digit; ++digit) {
        const int nibble = HexDigit(*digit);
        if (nibble < 0)
            return fallback;
        rgb = (rgb << 4) | (uint32_t)nibble;
    }
    return rgb;
}

static bool ParseSwitch(const wchar_t *value, bool fallback)
{
    if (lstrcmpiW(value, L"on") == 0)
        return true;
    if (lstrcmpiW(value, L"off") == 0)
        return false;
    return fallback;
}

static void ReadSettingsSection(const wchar_t *path, const wchar_t *section)
{
    wchar_t value[32];
    if (ReadValue(path, section, L"HapticFeedback", value, ARRAYSIZE(value))) {
        if (lstrcmpW(value, L"1") == 0)
            haptic_feedback = true;
        else if (lstrcmpW(value, L"0") == 0)
            haptic_feedback = false;
        else
            haptic_feedback = ParseSwitch(value, haptic_feedback);
    }
    if (ReadValue(path, section, L"HapticLowPercent", value, ARRAYSIZE(value))) {
        const unsigned int percent = ParsePercent(value, haptic_low_percent);
        if (percent <= 120)
            haptic_low_percent = percent;
    }
    if (ReadValue(path, section, L"Screenshot", value, ARRAYSIZE(value)))
        screenshot_enabled = ParseSwitch(value, screenshot_enabled);
    if (ReadValue(path, section, L"SteamOverlay", value, ARRAYSIZE(value)))
        steam_overlay_enabled = ParseSwitch(value, steam_overlay_enabled);

    wchar_t directory[ARRAYSIZE(screenshot_directory)];
    if (ReadValue(path, section, L"ScreenshotDirectory", directory, ARRAYSIZE(directory))) {
        if (lstrcmpiW(directory, L"auto") == 0)
            screenshot_directory[0] = L'\0';
        else if ((directory[0] && directory[1] == L':' &&
                  (directory[2] == L'\\' || directory[2] == L'/')) ||
                 (directory[0] == L'\\' && directory[1] == L'\\'))
            wcscpy_s(screenshot_directory, ARRAYSIZE(screenshot_directory), directory);
    }

    if (ReadValue(path, section, L"DualSenseRumbleBoost", value, ARRAYSIZE(value))) {
        if (lstrcmpiW(value, L"auto") == 0)
            dualsense_boost = -1;
        else if (lstrcmpiW(value, L"off") == 0)
            dualsense_boost = PROFILE_RUMBLE_DEFAULT;
        else if (lstrcmpiW(value, L"mild") == 0)
            dualsense_boost = PROFILE_RUMBLE_MILD;
        else if (lstrcmpiW(value, L"strong") == 0)
            dualsense_boost = PROFILE_RUMBLE_STRONG;
    }
}

static void ReadPlayerSection(const wchar_t *section, unsigned int index)
{
    struct PlayerSettings *player = &players[index];
    wchar_t value[32];
    if (ReadValue(settings_path, section, L"RumblePercent", value, ARRAYSIZE(value)))
        player->rumble_percent = ParsePercent(value, player->rumble_percent);
    wchar_t key[24];
    swprintf_s(key, ARRAYSIZE(key), L"Player%uRumblePercent", index + 1);
    if (ReadValue(settings_path, section, key, value, ARRAYSIZE(value)))
        player->rumble_percent = ParsePercent(value, player->rumble_percent);
    swprintf_s(key, ARRAYSIZE(key), L"Player%uLED", index + 1);
    if (ReadValue(settings_path, section, key, value, ARRAYSIZE(value)))
        player->led = ParseLed(value, player->led);
}

static SDL_GamepadButton ReadButtonBinding(const wchar_t *path, const wchar_t *section,
                                           const wchar_t *key, SDL_GamepadButton fallback)
{
    wchar_t value[32];
    if (!ReadValue(path, section, key, value, ARRAYSIZE(value)))
        return fallback;
    if (lstrcmpiW(value, L"auto") == 0)
        return SDL_GAMEPAD_BUTTON_COUNT;
    if (lstrcmpiW(value, L"off") == 0)
        return SDL_GAMEPAD_BUTTON_INVALID;

    char name[ARRAYSIZE(value)];
    if (!WideCharToMultiByte(CP_UTF8, 0, value, -1, name, ARRAYSIZE(name), NULL, NULL))
        return fallback;
    const SDL_GamepadButton input = SDL_GetGamepadButtonFromString(name);
    return input == SDL_GAMEPAD_BUTTON_INVALID ? fallback : input;
}

static void ReadButtonSection(const wchar_t *section, struct BridgeBindings *bindings)
{
    for (unsigned int i = 0; i < ARRAYSIZE(button_keys); ++i) {
        bindings->buttons[i] = ReadButtonBinding(settings_path, section, button_keys[i], bindings->buttons[i]);
        if (i != SDL_GAMEPAD_BUTTON_GUIDE) {
            wchar_t key[24];
            swprintf_s(key, ARRAYSIZE(key), L"%lsExtra", button_keys[i]);
            bindings->extra_buttons[i] = ReadButtonBinding(settings_path, section, key, bindings->extra_buttons[i]);
        }
    }
    bindings->screenshot = ReadButtonBinding(settings_path, section, L"Screenshot", bindings->screenshot);

    static const wchar_t *const trigger_keys[] = {L"LT", L"RT"};
    for (unsigned int i = 0; i < ARRAYSIZE(trigger_keys); ++i) {
        wchar_t value[32];
        if (!ReadValue(settings_path, section, trigger_keys[i], value, ARRAYSIZE(value)))
            continue;
        if (lstrcmpiW(value, L"auto") == 0)
            bindings->triggers[i] = (SDL_GamepadAxis)(SDL_GAMEPAD_AXIS_LEFT_TRIGGER + i);
        else if (lstrcmpiW(value, L"off") == 0)
            bindings->triggers[i] = SDL_GAMEPAD_AXIS_INVALID;
        else if (lstrcmpiW(value, L"lefttrigger") == 0)
            bindings->triggers[i] = SDL_GAMEPAD_AXIS_LEFT_TRIGGER;
        else if (lstrcmpiW(value, L"righttrigger") == 0)
            bindings->triggers[i] = SDL_GAMEPAD_AXIS_RIGHT_TRIGGER;
    }
}

const wchar_t *BridgeSettingsPath(void)
{
    return settings_path;
}

void LoadBridgeSettings(void)
{
#ifdef XINPUT_BRIDGE_TEAM_SONIC_RACING
    // Apply the profile default even when the optional INI is absent.
    // The transport checks device identity and connection per player.
    haptic_feedback = TsrProfileActive() != 0;
#endif
    if (!SettingsPath(settings_path, ARRAYSIZE(settings_path))) {
        settings_path[0] = L'\0';
        return;
    }
    profile_section = GameProfileSettingsSection();
    ReadSettingsSection(settings_path, L"general");
    if (profile_section)
        ReadSettingsSection(settings_path, profile_section);
}

struct ControllerSections {
    wchar_t names[6][64];
    unsigned int count;
};

static struct ControllerSections GetControllerSections(SDL_Gamepad *pad, bool buttons)
{
    struct ControllerSections sections = {0};
    if (!settings_path[0])
        return sections;

    const char *family = SDL_GetGamepadStringForType(SDL_GetRealGamepadType(pad));
    const unsigned int vendor = SDL_GetGamepadVendor(pad);
    const unsigned int product = SDL_GetGamepadProduct(pad);
    wchar_t profile_buttons[64];
    if (buttons && profile_section)
        swprintf_s(profile_buttons, ARRAYSIZE(profile_buttons), L"%ls.buttons", profile_section);
    const wchar_t *bases[] = {buttons ? L"buttons" : L"general",
                              buttons && profile_section ? profile_buttons : profile_section};
    for (unsigned int i = 0; i < ARRAYSIZE(bases) && bases[i]; ++i) {
        swprintf_s(sections.names[sections.count++], ARRAYSIZE(sections.names[0]), L"%ls", bases[i]);
        if (family)
            swprintf_s(sections.names[sections.count++], ARRAYSIZE(sections.names[0]), L"%ls.%hs", bases[i], family);
        if (vendor || product)
            swprintf_s(sections.names[sections.count++], ARRAYSIZE(sections.names[0]), L"%ls.%04x-%04x",
                bases[i], vendor, product);
    }
    return sections;
}

struct BridgeBindings ReadBridgeBindings(SDL_Gamepad *pad)
{
    struct BridgeBindings bindings;
    for (unsigned int i = 0; i < ARRAYSIZE(bindings.buttons); ++i) {
        bindings.buttons[i] = SDL_GAMEPAD_BUTTON_COUNT;
        bindings.extra_buttons[i] = SDL_GAMEPAD_BUTTON_INVALID;
    }
    bindings.screenshot = SDL_GAMEPAD_BUTTON_COUNT;
    bindings.triggers[0] = SDL_GAMEPAD_AXIS_LEFT_TRIGGER;
    bindings.triggers[1] = SDL_GAMEPAD_AXIS_RIGHT_TRIGGER;

    const struct ControllerSections sections = GetControllerSections(pad, true);
    for (unsigned int i = 0; i < sections.count; ++i) {
        wchar_t probe[3];
        if (GetPrivateProfileSectionW(sections.names[i], probe, ARRAYSIZE(probe), settings_path))
            ReadButtonSection(sections.names[i], &bindings);
    }
    return bindings;
}

void SetDefaultBridgePlayerLed(SDL_Gamepad *pad, unsigned int index, bool default_rgb)
{
    const SDL_GamepadType type = SDL_GetRealGamepadType(pad);
    if (type != SDL_GAMEPAD_TYPE_PS4 && type != SDL_GAMEPAD_TYPE_PS5)
        return;
    const SDL_PropertiesID props = SDL_GetGamepadProperties(pad);
    const bool rgb = SDL_GetBooleanProperty(props, SDL_PROP_GAMEPAD_CAP_RGB_LED_BOOLEAN, false);
    if (type == SDL_GAMEPAD_TYPE_PS4 && rgb) {
        // SDL's DualShock palette uses the player index.
        SDL_SetGamepadPlayerIndex(pad, index);
    } else if (type == SDL_GAMEPAD_TYPE_PS5 &&
               SDL_GetBooleanProperty(props, SDL_PROP_GAMEPAD_CAP_PLAYER_LED_BOOLEAN, false)) {
        SDL_SetGamepadPlayerIndex(pad, index);
        if (rgb && default_rgb)
            SetBridgeControllerLed(pad, 0, 0, 64);
    }
}

bool LoadBridgePlayerSettings(SDL_Gamepad *pad, unsigned int index)
{
    unsigned int initial = 100;
#ifdef XINPUT_BRIDGE_TEAM_SONIC_RACING
    initial = TsrRumbleDefault(pad);
#endif
    players[index] = (struct PlayerSettings){LED_AUTOMATIC, initial};
    const struct ControllerSections sections = GetControllerSections(pad, false);
    for (unsigned int i = 0; i < sections.count; ++i)
        ReadPlayerSection(sections.names[i], index);
    return players[index].led != LED_AUTOMATIC;
}

void ApplyBridgePlayerLedOverride(SDL_Gamepad *pad, unsigned int index)
{
    const uint32_t rgb = players[index].led;
    if (rgb != LED_AUTOMATIC)
        SetBridgeControllerLedOverride(pad, (Uint8)(rgb >> 16), (Uint8)(rgb >> 8), (Uint8)rgb);
}

unsigned int BridgeRumblePercent(unsigned int index)
{
    return players[index].rumble_percent;
}

enum ProfileRumbleGain BridgeDualSenseRumbleGain(enum ProfileRumbleGain fallback)
{
    return dualsense_boost < 0 ? fallback : (enum ProfileRumbleGain)dualsense_boost;
}

bool BridgeScreenshotEnabled(void)
{
    return screenshot_enabled;
}

bool BridgeSteamOverlayEnabled(void)
{
    return steam_overlay_enabled;
}

const wchar_t *BridgeScreenshotDirectory(void)
{
    return screenshot_directory;
}

bool BridgeHapticFeedbackEnabled(void)
{
    return haptic_feedback;
}

unsigned int BridgeHapticLowPercent(void)
{
    return haptic_low_percent;
}
