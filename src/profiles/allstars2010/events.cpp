#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <array>
#include <cstdint>
#include <cstring>
#include <intrin.h>
#include <MinHook.h>
#include "core/feedback/pilot_haptics.h"

namespace {
constexpr uintptr_t SounderStart = 0x76cb0;
constexpr uintptr_t UpdateSkidSound = 0x154100;
constexpr uintptr_t UpdateVehicleDrift = 0x1a7650;
constexpr uintptr_t StartNativeRumble = 0xa8f10;
constexpr uintptr_t StartBoostEffect = 0x150890;
constexpr uintptr_t AwardGadget = 0x139c10;
constexpr uintptr_t InteractionAwardReturn = 0xf4ffe;
constexpr uintptr_t FrontendNativeDispatch = 0x14bb00;
constexpr uintptr_t RacerManager = 0x829fc0;
constexpr uintptr_t LocalPlayerTable = 0x8f79d0;
constexpr uintptr_t RacerCount = 0x8f7a56;
constexpr uintptr_t RacerTable = 0x8f7a68;
constexpr uintptr_t InputSystem = 0x82a1b4;
constexpr uintptr_t RaceSession = 0x8f7a70;
constexpr uintptr_t FrontendRaceOverlay = 0x912384;
constexpr DWORD StartChannel = 0xc89fab90;
constexpr DWORD NarratorChannel = 0xd8c2bbb1;
constexpr DWORD MenuMoveChannel = 0x4cdcfddf;
constexpr DWORD MenuChangeChannel = 0xb63f1bf0;
constexpr DWORD MenuListChannel = 0x4d9829aa;
constexpr DWORD MenuCarouselChannel = 0x9158a2fa;
constexpr DWORD DriftSoundLease = 160;
constexpr DWORD DriftStateLease = 85;
constexpr unsigned int NativeBoost = 2;

uintptr_t game_image;
int (__thiscall *start_sounder)(void *);
void (__thiscall *update_skid_sound)(void *, unsigned int);
void (__thiscall *update_vehicle_drift)(void *);
void (__thiscall *start_native_rumble)(void *, unsigned int, unsigned int, uintptr_t, uintptr_t, float);
void (__thiscall *start_boost_effect)(void *);
thread_local unsigned int native_boost_level;
alignas(8) volatile LONG64 trigger_boost_events[4]{};
bool (__thiscall *award_gadget)(void *, DWORD, DWORD, float, DWORD);
void (__thiscall *frontend_native)(void *, unsigned int, void *);
thread_local bool individual_menu_move;
volatile LONG start_tick, narrator_tick;
std::array<volatile LONG, 4> navigation_ticks{};
volatile LONG drift_routes;
std::array<volatile LONG, 4> local_cars{}, drift_ticks{};
std::array<volatile LONG, 4> physics_seen{}, physics_ticks{}, boost_ticks{};
volatile LONG connected_pads, racing_pads;
std::array<volatile LONG, 4> pickup_ticks{};

template <typename T>
bool Read(uintptr_t address, T &result)
{
    SIZE_T bytes;
    return address >= 0x10000 && address <= UINTPTR_MAX - sizeof(result) &&
        ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void *>(address),
            &result, sizeof(result), &bytes) && bytes == sizeof(result);
}

DWORD Tick(volatile LONG &value)
{
    return static_cast<DWORD>(InterlockedCompareExchange(&value, 0, 0));
}

bool MenuPresentation(uintptr_t image)
{
    uint8_t in_race_overlay = 0, count = 0;
    uintptr_t session = 0, manager = 0;
    if (!Read(image + FrontendRaceOverlay, in_race_overlay) || in_race_overlay ||
        !Read(image + RacerCount, count) || count ||
        !Read(image + RaceSession, session) ||
        !Read(image + RacerManager, manager))
        return false;
    if (manager) {
        std::array<unsigned int, 2> racers;
        if (!Read(manager + 0x1100, racers) || racers[0] || racers[1])
            return false;
    }
    unsigned int phase = 0;
    return !session || (Read(session + 4, phase) && phase == 49);
}

bool NavigationChannel(DWORD id)
{
    return id == MenuMoveChannel || id == MenuChangeChannel ||
        id == MenuListChannel || id == MenuCarouselChannel;
}

constexpr unsigned int NoPort = 4;

unsigned int PadPort(uintptr_t manager, unsigned int player)
{
    uintptr_t pad;
    unsigned int port;
    if (!manager || player >= NoPort || !Read(manager + 0x0c + player * 4, pad) || !pad ||
        !Read(pad + 0x1d8, port) || port >= NoPort)
        return NoPort;
    return port;
}

uintptr_t InputManager()
{
    uintptr_t input, manager;
    return Read(game_image + InputSystem, input) && input && Read(input + 0x14, manager) ? manager : 0;
}

unsigned int MenuPadPort(unsigned int player)
{
    const uintptr_t manager = InputManager();
    const unsigned int port = PadPort(manager, player);
    if (port == NoPort || !(Tick(connected_pads) & (1u << port)))
        return NoPort;
    for (unsigned int other = 0; other < NoPort; ++other) {
        if (other != player && PadPort(manager, other) == port)
            return NoPort;
    }
    return port;
}

unsigned int SharedMenuPort()
{
    const DWORD connected = Tick(connected_pads);
    // The original P1 cue works with a single SDL port even before the
    // frontend has assigned distinct native player records.
    if (connected == 1)
        return 0;
    const uintptr_t manager = InputManager();
    const unsigned int first = PadPort(manager, 0);
    const unsigned int primary = first == NoPort ? 0 : first;
    for (unsigned int player = 1; player < NoPort; ++player) {
        const unsigned int port = PadPort(manager, player);
        if (port != NoPort && port != primary && (connected & (1u << port)))
            return NoPort;
    }
    return connected & (1u << primary) ? primary : NoPort;
}

void RecordNavigation(unsigned int port, DWORD now)
{
    if (port >= navigation_ticks.size())
        return;
    const DWORD previous = Tick(navigation_ticks[port]);
    if (!previous || now - previous >= 40)
        InterlockedCompareExchange(&navigation_ticks[port], static_cast<LONG>(now), static_cast<LONG>(previous));
}

constexpr unsigned int FrontendPlaySound = 0x1e00;
enum class SelectionGroup { Character, Vehicle };

struct MenuNativeSite {
    unsigned int instruction;
    uint16_t command;
    uint8_t argc;
    uint16_t line;
    SelectionGroup group;
};
constexpr MenuNativeSite MenuSites[] = {
    {14623, 0x414, 1, 1180, SelectionGroup::Character},
    {14634, 0x415, 1, 1180, SelectionGroup::Character},
    {14650, 0x414, 1, 1182, SelectionGroup::Character},
    {14678, FrontendPlaySound, 3, 1184, SelectionGroup::Character},
    {14805, FrontendPlaySound, 3, 1195, SelectionGroup::Character},
    {15473, 0x410, 1, 1267, SelectionGroup::Vehicle},
    {15484, 0x411, 1, 1267, SelectionGroup::Vehicle},
    {15507, 0x410, 1, 1271, SelectionGroup::Vehicle},
    {15568, FrontendPlaySound, 3, 1279, SelectionGroup::Vehicle},
    {15630, FrontendPlaySound, 3, 1289, SelectionGroup::Vehicle},
};
struct MenuInputQuery {
    uintptr_t vm;
    DWORD time;
    unsigned int player;
    SelectionGroup group;
};
thread_local MenuInputQuery menu_query;

const MenuNativeSite *FindMenuSite(uintptr_t vm, unsigned int service)
{
    if (service != FrontendPlaySound && service != 0x410 && service != 0x411 &&
        service != 0x414 && service != 0x415)
        return nullptr;
    uintptr_t module, ip;
    if (!Read(vm + 0x8, module) || !module || !Read(vm + 0x4, ip))
        return nullptr;
    constexpr std::array<char, 8> expected_magic = {'s','m','o','s','b','i','n','L'};
    std::array<char, 8> magic;
    std::array<DWORD, 2> code;
    if (!Read(module, magic) || magic != expected_magic || !Read(module + 0xc, code) ||
        code[0] != 80 || code[1] != 20727)
        return nullptr;
    const uintptr_t code_start = module + code[0];
    const unsigned int offset = ip >= code_start ? ip - code_start : 0;
    for (const auto &site : MenuSites) {
        if (service != site.command || offset != site.instruction + 8)
            continue;
        const std::array<uint8_t, 8> command = {
            0x32, site.argc, static_cast<uint8_t>(service), static_cast<uint8_t>(service >> 8),
            0x01, 0x00, static_cast<uint8_t>(site.line),
            static_cast<uint8_t>(site.line >> 8)
        };
        std::array<uint8_t, command.size()> actual;
        constexpr char expected_scene[] = "CHARACTER_SELECT\\INFO_0";
        char scene[sizeof(expected_scene)];
        if (Read(ip - command.size(), actual) && actual == command &&
            Read(code_start + 15897, scene) && std::memcmp(scene, expected_scene, sizeof(scene)) == 0)
            return &site;
    }
    return nullptr;
}

bool StackInteger(uintptr_t vm, uint16_t depth, unsigned int &value)
{
    uintptr_t values, tags;
    uint16_t count, capacity;
    uint8_t type;
    if (!Read(vm + 0xc, values) || !values || !Read(vm + 0x10, tags) || !tags ||
        !Read(vm + 0x14, capacity) || !Read(vm + 0x16, count) || count > capacity || count < depth)
        return false;
    const unsigned int entry = count - depth;
    return Read(tags + entry, type) && type == 2 && Read(values + 4 * entry, value);
}

// Read the game-player index that the native controller query actually uses.
// The sound command itself carries a sound name and no player argument.
bool ReadMenuQueryPlayer(uintptr_t arguments, unsigned int &player)
{
    DWORD count;
    uintptr_t values;
    return arguments && Read(arguments + 0x10, count) && count == 1 &&
        Read(arguments + 0xc, values) && values && Read(values, player) && player < NoPort;
}

void __fastcall ObserveFrontendNative(void *context, void *, unsigned int service, void *arguments)
{
    const uintptr_t vm = reinterpret_cast<uintptr_t>(context);
    const auto *site = FindMenuSite(vm, service);
    if (!site) {
        frontend_native(context, service, arguments);
        return;
    }

    const DWORD now = GetTickCount();
    if (site->command != FrontendPlaySound) {
        unsigned int player;
        menu_query = ReadMenuQueryPlayer(reinterpret_cast<uintptr_t>(arguments), player)
            ? MenuInputQuery{vm, now, player, site->group} : MenuInputQuery{};
        frontend_native(context, service, arguments);
        return;
    }

    const auto query = menu_query;
    menu_query = {};
    const bool has_owner = query.vm == vm && query.group == site->group && now - query.time <= 250;
    const bool sole_p1 = Tick(connected_pads) == 1;
    unsigned int choices = 0;
    const bool vehicle = site->group == SelectionGroup::Vehicle;
    const bool has_choices = vehicle && StackInteger(vm, 4, choices);
    if (vehicle && !has_choices && sole_p1 && (!has_owner || query.player == 0)) {
        frontend_native(context, service, arguments);
        return;
    }

    const bool selection_changed = !vehicle || (has_choices && choices > 1);
    unsigned int port = selection_changed && has_owner ? MenuPadPort(query.player) : NoPort;
    if (selection_changed && port == NoPort && sole_p1 && (!has_owner || query.player == 0))
        port = 0;
    const bool previous = individual_menu_move;
    individual_menu_move = true;
    frontend_native(context, service, arguments);
    individual_menu_move = previous;
    if (selection_changed && MenuPresentation(game_image)) {
        if (port < NoPort)
            RecordNavigation(port, GetTickCount());
    }
}

void ObserveLocalAward(uintptr_t car, DWORD now)
{
    const DWORD routes = Tick(drift_routes);
    const DWORD mask = Tick(racing_pads);
    if (!mask)
        return;
    unsigned int recipient = NoPort;
    for (unsigned int port = 0; port < pickup_ticks.size(); ++port) {
        const DWORD racer = (routes >> (port * 4)) & 0x0f;
        if (!(mask & (1u << port)) || !racer || Tick(local_cars[racer - 1]) != car)
            continue;
        if (recipient != NoPort)
            return;
        recipient = port;
    }
    if (recipient < NoPort)
        InterlockedExchange(&pickup_ticks[recipient], static_cast<LONG>(now));
}

bool __fastcall ObserveAwardGadget(void *car, void *, DWORD item, DWORD extra, float delay, DWORD source)
{
    const auto returning_to = reinterpret_cast<uintptr_t>(_ReturnAddress());
    const bool accepted = award_gadget(car, item, extra, delay, source);
    // Collectible_Behaviour sends the box award through this dispatch site.
    // The race may complete the award without starting the destruction sound.
    if (accepted && source == 1 && returning_to == game_image + InteractionAwardReturn)
        ObserveLocalAward(reinterpret_cast<uintptr_t>(car), GetTickCount());
    return accepted;
}

int __fastcall ObserveSounder(void *sounder, void *)
{
    uintptr_t channel;
    DWORD id = 0;
    if (Read(reinterpret_cast<uintptr_t>(sounder) + 0x24, channel))
        Read(channel + 4, id);
    const int result = start_sounder(sounder);
    if (result == 0 && id == StartChannel) {
        InterlockedExchange(&start_tick, static_cast<LONG>(GetTickCount()));
    } else if (result == 0 && id == NarratorChannel) {
        InterlockedExchange(&narrator_tick, static_cast<LONG>(GetTickCount()));
    } else if (result == 0 && NavigationChannel(id) && !individual_menu_move &&
        MenuPresentation(game_image)) {
        RecordNavigation(SharedMenuPort(), GetTickCount());
    }
    return result;
}

void __fastcall ObserveSkid(void *audio, void *, unsigned int surface)
{
    update_skid_sound(audio, surface);
    const uintptr_t object = reinterpret_cast<uintptr_t>(audio);
    uintptr_t owner;
    if (!Read(object + 0x3b0, owner) || !owner)
        return;
    for (unsigned int i = 0; i < local_cars.size(); ++i) {
        if (Tick(local_cars[i]) != owner)
            continue;
        uint8_t active;
        unsigned int mode;
        uintptr_t sounder;
        const bool heard = Read(object + 0x461, active) && active == 1 &&
            Read(object + 0x10, mode) && mode != 1 &&
            Read(object + 0x4a0, sounder) && sounder;
        InterlockedExchange(&drift_ticks[i], heard ? static_cast<LONG>(GetTickCount()) : 0);
        break;
    }
}

void __fastcall ObserveVehicleDrift(void *behaviour, void *)
{
    update_vehicle_drift(behaviour);
    const uintptr_t object = reinterpret_cast<uintptr_t>(behaviour);
    uintptr_t owner;
    unsigned int state;
    if (!Read(object + 0x10, owner) || !owner || !Read(object + 0x78, state))
        return;
    for (unsigned int i = 0; i < local_cars.size(); ++i) {
        if (Tick(local_cars[i]) != owner)
            continue;
        const bool drifting = state >= 1 && state <= 3;
        InterlockedExchange(&physics_ticks[i], drifting ? static_cast<LONG>(GetTickCount()) : 0);
        InterlockedExchange(&physics_seen[i], 1);
        break;
    }
}

unsigned int TurboLevel(uintptr_t audio)
{
    uintptr_t boost;
    uint8_t mini_boost;
    unsigned int levels;
    // The game's mini-boost path adds the released charge (1 through 3)
    // to this active total, then scales acceleration with the same charge.
    if (Read(audio + 0x3c4, boost) && boost && Read(boost + 0x195, mini_boost) && mini_boost == 1 &&
        Read(boost + 0x330, levels) && levels && levels <= 64)
        return levels <= 3 ? levels : 3;
    return 1;
}

void __fastcall ObserveBoostEffect(void *audio, void *)
{
    const unsigned int previous = native_boost_level;
    native_boost_level = TurboLevel(reinterpret_cast<uintptr_t>(audio));
    start_boost_effect(audio);
    native_boost_level = previous;
}

void __fastcall ObserveNativeRumble(void *manager, void *, unsigned int player, unsigned int effect,
    uintptr_t low, uintptr_t high, float gain)
{
    start_native_rumble(manager, player, effect, low, high, gain);
    const DWORD connected = Tick(racing_pads);
    if (effect != NativeBoost || player >= boost_ticks.size() || !connected || (!low && !high))
        return;
    uintptr_t pad;
    unsigned int port;
    if (!Read(reinterpret_cast<uintptr_t>(manager) + 0x0c + player * 4, pad) || !pad ||
        !Read(pad + 0x1d8, port) || port >= boost_ticks.size() || !(connected & (1u << port)))
        return;
    // The game keeps one attack/hold/release record per motor and effect.
    // Only augment a request the native queue actually accepted.
    const uintptr_t record = pad + 0x214 + effect * 32;
    const auto started = [](uintptr_t address, uintptr_t expected) {
        std::array<uintptr_t, 2> current;
        return expected && Read(address, current) && current[0] == expected && current[1] == 0;
    };
    if (started(record, low) || started(record + 16, high)) {
        const DWORD now = GetTickCount();
        const DWORD last = Tick(boost_ticks[port]);
        if (!last || now - last >= 100) {
            InterlockedExchange(&boost_ticks[port], static_cast<LONG>(now));
            if (native_boost_level) {
                const uint64_t event = (static_cast<uint64_t>(now) << 32) | native_boost_level;
                InterlockedExchange64(&trigger_boost_events[port], static_cast<LONG64>(event));
            }
        }
    }
}

bool DriftActive(unsigned int index, DWORD now)
{
    if (Tick(physics_seen[index])) {
        const DWORD tick = Tick(physics_ticks[index]);
        return tick && now - tick < DriftStateLease;
    }
    const DWORD tick = Tick(drift_ticks[index]);
    return tick && now - tick < DriftSoundLease;
}

// Linear controller impulses. Only event timestamps and player ownership are inputs.
float Pulse(DWORD tick, DWORD now, DWORD length, float peak)
{
    const DWORD elapsed = now - tick;
    if (!tick || elapsed >= length)
        return 0.f;
    return peak * (1.f - static_cast<float>(elapsed) / length);
}

float Boost(unsigned int index, DWORD now)
{
    return (Tick(racing_pads) & (1u << index)) ? Pulse(Tick(boost_ticks[index]), now, 210, 1.f) : 0.f;
}

float NavigationCue(unsigned int index, DWORD now)
{
    return (Tick(connected_pads) & (1u << index)) ? Pulse(Tick(navigation_ticks[index]), now, 56, 1.f) : 0.f;
}

float PickupCue(unsigned int index, DWORD now)
{
    return (Tick(racing_pads) & (1u << index)) ? Pulse(Tick(pickup_ticks[index]), now, 56, 0.85f) : 0.f;
}

float MenuCue(DWORD now)
{
    const float start = Pulse(Tick(start_tick), now, 110, 0.65f);
    const float title = Pulse(Tick(narrator_tick), now, 230, 0.42f);
    return start > title ? start : title;
}

float Drift(unsigned int index, DWORD now)
{
    if (!(Tick(racing_pads) & (1u << index)))
        return 0.f;
    const unsigned int racer = (Tick(drift_routes) >> (index * 4)) & 0x0f;
    return racer && DriftActive(racer - 1, now) ? 0.40f : 0.f;
}

float Cue(unsigned int index, DWORD now)
{
    const float cue = index == 0 && (Tick(connected_pads) & 1u) ? MenuCue(now) : 0.f;
    return cue;
}

template <size_t N>
bool Observe(uintptr_t rva, const std::array<uint8_t, N> &expected, void *observer, void **original)
{
    const uintptr_t address = game_image + rva;
    std::array<uint8_t, N> bytes{};
    if (!Read(address, bytes) || bytes != expected)
        return false;
    void *target = reinterpret_cast<void *>(address);
    if (MH_CreateHook(target, observer, original) != MH_OK)
        return false;
    if (MH_EnableHook(target) == MH_OK)
        return true;
    MH_RemoveHook(target);
    return false;
}
}

extern "C" bool StartAllStarsHapticEvents(uintptr_t image)
{
    game_image = image;
    const MH_STATUS initialized = MH_Initialize();
    if (initialized != MH_OK && initialized != MH_ERROR_ALREADY_INITIALIZED)
        return false;
    constexpr std::array<uint8_t, 13> start_bytes = {
        0x8b, 0xc1, 0xb9, 0x01, 0x00, 0x00, 0x00, 0x89, 0x88, 0x80, 0x00, 0x00, 0x00
    };
    constexpr std::array<uint8_t, 13> skid_bytes = {
        0x56, 0x8b, 0xf1, 0x83, 0x7e, 0x10, 0x01, 0x0f, 0x84, 0xe4, 0x00, 0x00, 0x00
    };
    constexpr std::array<uint8_t, 16> drift_bytes = {
        0x51, 0x56, 0x8b, 0xf1, 0x8b, 0x46, 0x78, 0x83,
        0xf8, 0x05, 0x0f, 0x87, 0x95, 0x02, 0x00, 0x00
    };
    constexpr std::array<uint8_t, 12> rumble_bytes = {
        0xa1, 0x30, 0xb5, 0xcd, 0x00, 0x69, 0xc0, 0xac, 0x00, 0x00, 0x00, 0x56
    };
    constexpr std::array<uint8_t, 15> boost_effect_bytes = {
        0x56, 0x68, 0xb7, 0x1d, 0xc1, 0x04, 0x6a, 0x05, 0x68, 0xf8, 0x9b, 0x6a, 0x00, 0x8b, 0xf1
    };
    constexpr std::array<uint8_t, 14> award_bytes = {
        0x55, 0x8b, 0xec, 0x83, 0xe4, 0xf0, 0xa1, 0xc0, 0x9f, 0xc2, 0x00, 0x83, 0xec, 0x14
    };
    constexpr std::array<uint8_t, 7> interaction_bytes = {0x8b, 0xce, 0xe8, 0x12, 0x4c, 0x04, 0x00};
    constexpr std::array<uint8_t, 16> frontend_bytes = {
        0x8b, 0x44, 0x24, 0x04, 0x0f, 0xb6, 0xd4, 0x8b, 0x14, 0xd5, 0xf0, 0x69, 0x6f, 0x00, 0x56, 0x8b
    };
    std::array<uint8_t, interaction_bytes.size()> actual_interaction;
    const bool item_ready = Read(image + InteractionAwardReturn - interaction_bytes.size(), actual_interaction) &&
        actual_interaction == interaction_bytes && Observe(AwardGadget, award_bytes,
            reinterpret_cast<void *>(ObserveAwardGadget), reinterpret_cast<void **>(&award_gadget));
    const bool title_ready = Observe(SounderStart, start_bytes, reinterpret_cast<void *>(ObserveSounder),
        reinterpret_cast<void **>(&start_sounder));
    const bool drift_ready = Observe(UpdateSkidSound, skid_bytes, reinterpret_cast<void *>(ObserveSkid),
        reinterpret_cast<void **>(&update_skid_sound));
    const bool physics_ready = Observe(UpdateVehicleDrift, drift_bytes,
        reinterpret_cast<void *>(ObserveVehicleDrift), reinterpret_cast<void **>(&update_vehicle_drift));
    const bool boost_ready = Observe(StartNativeRumble, rumble_bytes,
        reinterpret_cast<void *>(ObserveNativeRumble), reinterpret_cast<void **>(&start_native_rumble));
    if (boost_ready)
        Observe(StartBoostEffect, boost_effect_bytes,
        reinterpret_cast<void *>(ObserveBoostEffect), reinterpret_cast<void **>(&start_boost_effect));
    const bool frontend_ready = Observe(FrontendNativeDispatch, frontend_bytes,
        reinterpret_cast<void *>(ObserveFrontendNative), reinterpret_cast<void **>(&frontend_native));
    if (!title_ready && !drift_ready && !physics_ready && !boost_ready && !item_ready && !frontend_ready)
        return false;
    SetPilotCueReader(Cue);
    SetPilotBoostReader(Boost);
    SetPilotDriftReader(Drift);
    SetPilotNavigationReader(NavigationCue);
    SetPilotPickupReader(PickupCue);
    return true;
}

static DWORD DriftRoutes(const std::array<uintptr_t, 4> &cars, unsigned int humans, unsigned int pad_mask)
{
    const uintptr_t manager = InputManager();
    DWORD routes = 0, claimed = 0, ambiguous = 0;
    if (manager) {
        for (unsigned int i = 0; i < cars.size(); ++i) {
            uintptr_t racer_input;
            unsigned int game_player;
            if (!cars[i] || !Read(cars[i] + 0x9f0, racer_input) || !racer_input ||
                !Read(racer_input + 0x1c, game_player))
                continue;
            const unsigned int port = PadPort(manager, game_player);
            if (port == NoPort || !(pad_mask & (1u << port)))
                continue;
            const DWORD bit = 1u << port;
            if (claimed & bit) {
                ambiguous |= bit;
                routes &= ~(0x0fu << (4 * port));
            } else {
                claimed |= bit;
                routes |= (i + 1) << (4 * port);
            }
        }
    }
    // Preserve the observed one-pad path when the game has not bound a port.
    if (!routes && !ambiguous && humans == 1 && cars[0] && pad_mask && !(pad_mask & (pad_mask - 1))) {
        unsigned long index;
        if (_BitScanForward(&index, pad_mask))
            routes = 1u << (4 * index);
    }
    return routes;
}

extern "C" uint64_t AllStarsTurboTriggerEvent(unsigned int port)
{
    if (port >= boost_ticks.size() || !(Tick(racing_pads) & (1u << port)))
        return 0;
    return static_cast<uint64_t>(InterlockedCompareExchange64(&trigger_boost_events[port], 0, 0));
}

extern "C" void UpdateAllStarsHapticEvents(bool racing, unsigned int pad_mask)
{
    InterlockedExchange(&connected_pads, static_cast<LONG>(pad_mask));
    InterlockedExchange(&racing_pads, racing ? static_cast<LONG>(pad_mask) : 0);
    const bool menu = pad_mask && !racing && MenuPresentation(game_image);
    if (!menu) {
        InterlockedExchange(&start_tick, 0);
        InterlockedExchange(&narrator_tick, 0);
    }
    std::array<uintptr_t, 4> cars{};
    unsigned int humans = 0;
    uintptr_t manager, records;
    uint8_t count;
    if (racing && Read(game_image + RacerManager, manager) && Read(manager + 0x1104, humans) &&
        humans >= 1 && humans <= cars.size() && Read(game_image + RacerCount, count) &&
        count >= humans && count <= 16 && Read(game_image + RacerTable, records) && records) {
        for (unsigned int i = 0; i < humans; ++i) {
            uint8_t racer;
            if (!Read(game_image + LocalPlayerTable + i * 8, racer) || racer >= count)
                continue;
            const uintptr_t record = records + 0x90 * racer;
            unsigned int local;
            if (Read(record + 0x80, local) && local == i)
                Read(record + 0x8c, cars[i]);
        }
    }
    for (unsigned int i = 0; i < cars.size(); ++i) {
        if (Tick(local_cars[i]) != cars[i]) {
            InterlockedExchange(&drift_ticks[i], 0);
            InterlockedExchange(&physics_ticks[i], 0);
            InterlockedExchange(&physics_seen[i], 0);
            InterlockedExchange(&local_cars[i], static_cast<LONG>(cars[i]));
        }
        if (!racing || !(pad_mask & (1u << i))) {
            InterlockedExchange(&boost_ticks[i], 0);
            InterlockedExchange64(&trigger_boost_events[i], 0);
            InterlockedExchange(&pickup_ticks[i], 0);
        }
        if (!menu || !(pad_mask & (1u << i)))
            InterlockedExchange(&navigation_ticks[i], 0);
    }
    InterlockedExchange(&drift_routes, static_cast<LONG>(DriftRoutes(cars, humans, pad_mask)));
}
